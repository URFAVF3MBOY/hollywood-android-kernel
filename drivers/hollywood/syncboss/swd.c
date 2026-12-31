// SPDX-License-Identifier: GPL-2.0-only

#include <linux/device.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/sysfs.h>

static ssize_t update_status_show(struct device *dev, struct device_attribute *attr,
				  char *buf)
{
	return sysfs_emit(buf, "idle\n");
}
static DEVICE_ATTR_RO(update_status);

static ssize_t update_firmware_show(struct device *dev, struct device_attribute *attr,
				    char *buf)
{
	return sysfs_emit(buf, "idle\n");
}

static ssize_t update_firmware_store(struct device *dev, struct device_attribute *attr,
				     const char *buf, size_t count)
{
	dev_warn(dev, "firmware update refused\n");
	return -EPERM;
}
static DEVICE_ATTR_RW(update_firmware);

static struct attribute *swd_attrs[] = {
	&dev_attr_update_status.attr,
	&dev_attr_update_firmware.attr,
	NULL
};
ATTRIBUTE_GROUPS(swd);

static int swd_probe(struct platform_device *pdev)
{
	return 0;
}

static const struct of_device_id swd_match[] = {
	{ .compatible = "meta,swd" },
	{ }
};

static struct platform_driver swd_driver = {
	.probe = swd_probe,
	.driver = {
		.name = "meta_swd",
		.of_match_table = swd_match,
		.dev_groups = swd_groups,
	},
};
builtin_platform_driver(swd_driver);
