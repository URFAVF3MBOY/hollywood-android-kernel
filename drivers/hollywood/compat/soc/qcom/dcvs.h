#ifndef _HW_SOC_QCOM_DCVS_H
#define _HW_SOC_QCOM_DCVS_H
#include <linux/errno.h>
#include <linux/types.h>

enum dcvs_hw_type { DCVS_DDR, DCVS_LLCC, DCVS_L3, DCVS_DDRQOS };
enum dcvs_path_type { DCVS_SLOW_PATH, DCVS_FAST_PATH };

struct dcvs_freq {
	u32 ib;
	u32 ab;
	enum dcvs_hw_type hw_type;
};

static inline int qcom_dcvs_register_voter(const char *name, enum dcvs_hw_type hw_type,
		enum dcvs_path_type path)
{
	return -ENODEV;
}

static inline int qcom_dcvs_unregister_voter(const char *name, enum dcvs_hw_type hw_type,
		enum dcvs_path_type path)
{
	return -ENODEV;
}

static inline int qcom_dcvs_update_votes(const char *name, struct dcvs_freq *votes,
		u32 update_mask, enum dcvs_path_type path)
{
	return -ENODEV;
}

static inline int qcom_dcvs_hw_minmax_get(enum dcvs_hw_type hw_type, u32 *min, u32 *max)
{
	return -ENODEV;
}
#endif
