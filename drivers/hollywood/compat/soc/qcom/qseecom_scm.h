#ifndef _HW_SOC_QCOM_QSEECOM_SCM_H
#define _HW_SOC_QCOM_QSEECOM_SCM_H
#include <linux/firmware/qcom/qcom_scm.h>
#include <linux/types.h>

#define MAX_SCM_ARGS	10
#define MAX_SCM_RETS	3

#define SCM_SVC_INFO		0x6
#define SCM_SVC_ES		0x10
#define SCM_SVC_TZSCHEDULER	0xfc

#define SCM_SIP_FNID(s, c)	((((s) & 0xff) << 8) | ((c) & 0xff) | 0x02000000)

enum scm_arg_types {
	SCM_VAL,
	SCM_RO,
	SCM_RW,
	SCM_BUFVAL,
};

#define SCM_ARGS_IMPL(num, a, b, c, d, e, f, g, h, i, j, ...) (\
	(((a) & 0xff) << 4) | (((b) & 0xff) << 6) | \
	(((c) & 0xff) << 8) | (((d) & 0xff) << 10) | \
	(((e) & 0xff) << 12) | (((f) & 0xff) << 14) | \
	(((g) & 0xff) << 16) | (((h) & 0xff) << 18) | \
	(((i) & 0xff) << 20) | (((j) & 0xff) << 22) | \
	((num) & 0xffff))
#define SCM_ARGS(...) SCM_ARGS_IMPL(__VA_ARGS__, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)

struct qseecom_scm_desc {
	u32 arginfo;
	u64 args[MAX_SCM_ARGS];
	u64 ret[MAX_SCM_RETS];
};

static inline int qcom_scm_qseecom_call(u32 fnid, struct qseecom_scm_desc *desc, bool retry)
{
	return qcom_scm_tz_call(fnid, desc->arginfo, desc->args, desc->ret, retry);
}
#endif
