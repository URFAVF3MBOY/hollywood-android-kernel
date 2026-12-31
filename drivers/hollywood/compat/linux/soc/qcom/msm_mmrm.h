#ifndef _HW_LINUX_SOC_QCOM_MSM_MMRM_H
#define _HW_LINUX_SOC_QCOM_MSM_MMRM_H
#include <linux/clk.h>
#include <linux/types.h>

#define MMRM_CLK_CLIENT_NAME_SIZE 128
#define MMRM_CLIENT_DATA_FLAG_RESERVE_ONLY 0x0001

enum mmrm_client_domain { MMRM_CLIENT_DOMAIN_DISPLAY = 0x2 };
enum mmrm_client_type { MMRM_CLIENT_CLOCK };
enum mmrm_client_priority { MMRM_CLIENT_PRIOR_HIGH = 0x1, MMRM_CLIENT_PRIOR_LOW = 0x2 };
enum mmrm_client_notifier_type { MMRM_CLIENT_RESOURCE_VALUE_CHANGE = 0x1 };

struct mmrm_client {
	int client_uid;
};

struct mmrm_client_notifier_data {
	enum mmrm_client_notifier_type cb_type;
	union {
		struct {
			unsigned long old_val;
			unsigned long new_val;
		} val_chng;
	} cb_data;
	void *pvt_data;
};

struct mmrm_client_desc {
	enum mmrm_client_type client_type;
	union {
		struct {
			u32 client_domain;
			u32 client_id;
			char name[MMRM_CLK_CLIENT_NAME_SIZE];
			struct clk *clk;
		} desc;
	} client_info;
	enum mmrm_client_priority priority;
	void *pvt_data;
	int (*notifier_callback_fn)(struct mmrm_client_notifier_data *data);
};

struct mmrm_client_data {
	u32 num_hw_blocks;
	u32 flags;
};

static inline bool mmrm_client_check_scaling_supported(enum mmrm_client_type type, u32 domain)
{
	return false;
}
#endif
