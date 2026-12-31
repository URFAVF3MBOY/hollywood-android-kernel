// SPDX-License-Identifier: GPL-2.0-only

#include <linux/firmware.h>
#include <linux/init.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/remoteproc.h>
#include <linux/workqueue.h>

#define DSP_TRIES	600

static void dsp_boot(struct work_struct *work);
static DECLARE_DELAYED_WORK(dsp_work, dsp_boot);
static int dsp_tries;

static void dsp_boot(struct work_struct *work)
{
	const struct firmware *fw;
	struct rproc *rproc = NULL;
	struct device_node *np;

	np = of_find_compatible_node(NULL, NULL, "qcom,sm8250-cdsp-pas");
	if (!np)
		return;
	if (of_device_is_available(np))
		rproc = rproc_get_by_phandle(np->phandle);
	of_node_put(np);

	if (rproc && rproc->state == RPROC_RUNNING)
		goto put;
	if (rproc && !firmware_request_nowarn(&fw, rproc->firmware, &rproc->dev)) {
		release_firmware(fw);
		if (rproc_boot(rproc))
			dev_err(&rproc->dev, "boot failed\n");
		goto put;
	}
	if (++dsp_tries < DSP_TRIES)
		schedule_delayed_work(&dsp_work, HZ / 2);
put:
	if (rproc)
		rproc_put(rproc);
}

static int __init dsp_init(void)
{
	schedule_delayed_work(&dsp_work, 5 * HZ);
	return 0;
}
late_initcall(dsp_init);
