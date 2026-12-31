#ifndef _HW_SOC_QCOM_MSM_PERFORMANCE_H
#define _HW_SOC_QCOM_MSM_PERFORMANCE_H
#include <linux/types.h>

enum gfx3d_perf_evt_type { MSM_PERF_GFX };
enum msm_perf_evt { MSM_PERF_INVAL, MSM_PERF_QUEUE, MSM_PERF_SUBMIT, MSM_PERF_RETIRED };

static inline void msm_perf_events_update(int client, int evt, u32 pid, u32 ctx_id,
		u32 timestamp, bool end_of_frame)
{
}
#endif
