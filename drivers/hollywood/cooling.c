// SPDX-License-Identifier: GPL-2.0-only

#include <linux/err.h>
#include <linux/init.h>
#include <linux/of.h>
#include <linux/thermal.h>

struct hw_cooling {
	const char *name;
	unsigned long max;
	unsigned long cur;
};

static struct hw_cooling devs[] = {
	{ "battery", 4 },
	{ "cdsp", 10 },
	{ "hvx", 10 },
	{ "npu", 5 },
	{ "thermal-devfreq-0", 5 },
};

static int hw_get_max(struct thermal_cooling_device *cdev, unsigned long *state)
{
	struct hw_cooling *c = cdev->devdata;

	*state = c->max;
	return 0;
}

static int hw_get_cur(struct thermal_cooling_device *cdev, unsigned long *state)
{
	struct hw_cooling *c = cdev->devdata;

	*state = c->cur;
	return 0;
}

static int hw_set_cur(struct thermal_cooling_device *cdev, unsigned long state)
{
	struct hw_cooling *c = cdev->devdata;

	if (state > c->max)
		return -EINVAL;
	c->cur = state;
	return 0;
}

static const struct thermal_cooling_device_ops hw_cooling_ops = {
	.get_max_state = hw_get_max,
	.get_cur_state = hw_get_cur,
	.set_cur_state = hw_set_cur,
};

static int __init hw_cooling_init(void)
{
	struct device_node *np __free(device_node) =
		of_find_compatible_node(NULL, NULL, "pwm-tach-fan");
	struct thermal_cooling_device *cdev;
	int i;

	if (!np)
		return 0;

	for (i = 0; i < ARRAY_SIZE(devs); i++) {
		cdev = thermal_cooling_device_register(devs[i].name, &devs[i], &hw_cooling_ops);
		if (IS_ERR(cdev))
			pr_err("hollywood: no %s cooling: %ld\n", devs[i].name, PTR_ERR(cdev));
		else
			pr_info("hollywood: %s cooling is a stand-in\n", devs[i].name);
	}
	return 0;
}
late_initcall(hw_cooling_init);
