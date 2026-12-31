// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2017-2020, The Linux Foundation. All rights reserved.
 */

#include <linux/err.h>
#include <linux/ktime.h>
#include <linux/math64.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/power_supply.h>
#include <linux/string.h>
#include <linux/thermal.h>

#define COEFFICIENT_SCALAR 10000
#define SMOOTHING_MAX 100
#define SMOOTHING_STEP 10
#define MAX_ZONES 10

struct vs_zone {
	struct thermal_zone_device *tz;
	struct thermal_zone_device *est;
	int scale;
	int est_coeff;
	int est_int;
};

struct vs_coeffs {
	int c[MAX_ZONES];
	int intercept;
};

struct vs {
	struct device *dev;
	struct mutex lock;
	struct vs_zone z[MAX_ZONES];
	int count;
	bool max;
	bool has_bounds;
	int lb, ub;
	struct vs_coeffs charging;
	struct vs_coeffs discharging;
	struct thermal_zone_device *fallback;
	int fallback_scale;
	int fallback_tolerance;
	int smoothing;
	ktime_t smoothing_time;
	const char *psy_name;
};

static bool vs_is_charging(struct vs *vs)
{
	union power_supply_propval val = {};
	struct power_supply *psy;
	bool charging;

	if (!vs->psy_name)
		return false;
	psy = power_supply_get_by_name(vs->psy_name);
	if (!psy)
		return false;
	charging = !power_supply_get_property(psy, POWER_SUPPLY_PROP_CURRENT_NOW, &val) &&
		   val.intval > 0;
	power_supply_put(psy);
	return charging;
}

static int vs_read(struct vs *vs, struct vs_zone *z, int *temp)
{
	int ret;

	ret = thermal_zone_get_temp(z->tz, temp);
	if (!ret)
		*temp *= z->scale;
	if (!vs->has_bounds || !z->est)
		return ret;
	if (!ret && *temp >= vs->lb && *temp <= vs->ub)
		return 0;

	ret = thermal_zone_get_temp(z->est, temp);
	if (ret)
		return ret;
	*temp = div_s64((s64)*temp * z->est_coeff, COEFFICIENT_SCALAR) + z->est_int;
	return 0;
}

static s64 vs_sum(struct vs *vs, struct vs_coeffs *k, const int *t)
{
	s64 sum = 0;
	int i;

	for (i = 0; i < vs->count; i++)
		sum += (s64)k->c[i] * t[i];
	return div_s64(sum, COEFFICIENT_SCALAR) + k->intercept;
}

static int vs_get_temp(struct thermal_zone_device *tz, int *temp)
{
	struct vs *vs = thermal_zone_device_priv(tz);
	int t[MAX_ZONES];
	int i, ret, fb, max = INT_MIN;
	bool charging;
	ktime_t now;
	s64 res;

	for (i = 0; i < vs->count; i++) {
		ret = vs_read(vs, &vs->z[i], &t[i]);
		if (ret)
			return ret;
		max = max(max, t[i]);
	}
	if (vs->max) {
		*temp = max;
		return 0;
	}

	charging = vs_is_charging(vs);
	now = ktime_get_boottime();

	mutex_lock(&vs->lock);
	if (ktime_ms_delta(now, vs->smoothing_time) > MSEC_PER_SEC) {
		vs->smoothing += charging ? SMOOTHING_STEP : -SMOOTHING_STEP;
		vs->smoothing = clamp(vs->smoothing, 0, SMOOTHING_MAX);
		vs->smoothing_time = now;
	}
	res = vs_sum(vs, &vs->charging, t) * vs->smoothing +
	      vs_sum(vs, &vs->discharging, t) * (SMOOTHING_MAX - vs->smoothing);
	mutex_unlock(&vs->lock);
	res = div_s64(res, SMOOTHING_MAX);

	if (vs->fallback && !thermal_zone_get_temp(vs->fallback, &fb)) {
		fb *= vs->fallback_scale;
		if (abs(res - fb) > vs->fallback_tolerance)
			res = fb;
	}
	*temp = res;
	return 0;
}

static const struct thermal_zone_device_ops vs_ops = {
	.get_temp = vs_get_temp,
};

static int vs_parse_coeffs(struct vs *vs, const char *name, struct vs_coeffs *k)
{
	struct device_node *np __free(device_node) = of_get_child_by_name(vs->dev->of_node, name);
	int ret;

	if (!np)
		return -EINVAL;
	ret = of_property_read_u32_array(np, "tz-coefficients", (u32 *)k->c, vs->count);
	if (ret)
		return ret;
	return of_property_read_s32(np, "intercept", &k->intercept);
}

static int vs_parse(struct vs *vs)
{
	struct device_node *np = vs->dev->of_node;
	const char *name;
	int i, ret;
	u32 b[2];

	vs->count = of_property_count_strings(np, "thermal-zones");
	if (vs->count <= 0 || vs->count > MAX_ZONES)
		return -EINVAL;

	vs->max = of_property_read_bool(np, "hollywood,max");
	vs->has_bounds = !of_property_read_u32_array(np, "thermal-zone-fault-estimator-bounds", b, 2);
	if (vs->has_bounds) {
		vs->lb = b[0];
		vs->ub = b[1];
	}

	for (i = 0; i < vs->count; i++) {
		struct vs_zone *z = &vs->z[i];

		ret = of_property_read_string_index(np, "thermal-zones", i, &name);
		if (ret)
			return ret;
		z->tz = thermal_zone_get_zone_by_name(name);
		if (IS_ERR(z->tz))
			return dev_err_probe(vs->dev, -EPROBE_DEFER, "no zone %s\n", name);
		z->scale = 1;
		of_property_read_u32_index(np, "thermal-zone-scaling-factors", i, &z->scale);

		if (!vs->has_bounds)
			continue;
		ret = of_property_read_string_index(np, "thermal-zone-fault-estimator-zones", i, &name);
		if (ret)
			return ret;
		if (!strcmp(name, "NA"))
			continue;
		z->est = thermal_zone_get_zone_by_name(name);
		if (IS_ERR(z->est))
			return dev_err_probe(vs->dev, -EPROBE_DEFER, "no zone %s\n", name);
		ret = of_property_read_u32_index(np, "thermal-zone-fault-estimator-values", i * 2,
						 &z->est_coeff);
		if (!ret)
			ret = of_property_read_u32_index(np, "thermal-zone-fault-estimator-values",
							 i * 2 + 1, &z->est_int);
		if (ret)
			return ret;
	}
	if (vs->max)
		return 0;

	ret = vs_parse_coeffs(vs, "charging", &vs->charging);
	if (!ret)
		ret = vs_parse_coeffs(vs, "discharging", &vs->discharging);
	if (ret)
		return ret;

	of_property_read_string(np, "hollywood,battery", &vs->psy_name);
	if (!of_property_read_string(np, "fallback-thermal-zone", &name)) {
		vs->fallback = thermal_zone_get_zone_by_name(name);
		if (IS_ERR(vs->fallback))
			return dev_err_probe(vs->dev, -EPROBE_DEFER, "no zone %s\n", name);
		vs->fallback_scale = 1;
		of_property_read_u32(np, "fallback-thermal-zone-scaling-factor", &vs->fallback_scale);
		ret = of_property_read_u32(np, "fallback-tolerance", &vs->fallback_tolerance);
		if (ret)
			return ret;
	}
	return 0;
}

static int vs_probe(struct platform_device *pdev)
{
	struct thermal_zone_device *tz;
	struct vs *vs;
	int ret;

	vs = devm_kzalloc(&pdev->dev, sizeof(*vs), GFP_KERNEL);
	if (!vs)
		return -ENOMEM;
	vs->dev = &pdev->dev;
	mutex_init(&vs->lock);

	ret = vs_parse(vs);
	if (ret)
		return ret;

	tz = devm_thermal_of_zone_register(&pdev->dev, 0, vs, &vs_ops);
	if (IS_ERR(tz))
		return dev_err_probe(&pdev->dev, PTR_ERR(tz), "no thermal zone\n");
	return 0;
}

static const struct of_device_id vs_match[] = {
	{ .compatible = "oculus,virtual-sensor" },
	{}
};
MODULE_DEVICE_TABLE(of, vs_match);

static struct platform_driver vs_driver = {
	.probe = vs_probe,
	.driver = {
		.name = "oculus-virtual-sensor",
		.of_match_table = vs_match,
		.suppress_bind_attrs = true,
	},
};
module_platform_driver(vs_driver);

MODULE_DESCRIPTION("Quest 2 virtual sensors");
MODULE_LICENSE("GPL");
