#ifndef _HW_LINUX_QCOM_IO_PGTABLE_H
#define _HW_LINUX_QCOM_IO_PGTABLE_H
#include <linux/io-pgtable.h>

#define QCOM_ARM_64_LPAE_S1 ARM_64_LPAE_S1

struct qcom_io_pgtable_info {
	struct io_pgtable_cfg cfg;
};

static inline struct io_pgtable_ops *qcom_alloc_io_pgtable_ops(enum io_pgtable_fmt fmt,
		struct qcom_io_pgtable_info *info, void *cookie)
{
	return alloc_io_pgtable_ops(fmt, &info->cfg, cookie);
}

#define qcom_free_io_pgtable_ops free_io_pgtable_ops
#endif
