#include <linux/of.h>

#define CONFIG_QCOM_KGSL 1
#define CONFIG_QCOM_KGSL_IDLE_TIMEOUT 80
#define CONFIG_QCOM_KGSL_SORT_POOL 1
#define CONFIG_QCOM_KGSL_CONTEXT_DEBUG 1
#define CONFIG_QCOM_ADRENO_DEFAULT_GOVERNOR "msm-adreno-tz"
#define CONFIG_QCOM_KGSL_POOL 1

#define QCOM_ICC_TAG_PERF_MODE 0
#define qcom_clk_dump(clk, regulator, calltrace) do { } while (0)

#define qcom_scm_kgsl_set_smmu_aperture qcom_scm_set_gpu_smmu_aperture
#define qcom_scm_kgsl_init_regs qcom_scm_gpu_init_regs
#define qcom_scm_pas_shutdown_retry qcom_scm_pas_shutdown
#define qcom_scm_kgsl_set_smmu_lpac_aperture(cb) (-EOPNOTSUPP)
#define qcom_scm_kgsl_dcvs_tuning(mingap, penalty, numbusy) (-EOPNOTSUPP)
#define qcom_scm_dcvs_update(level, total, busy) (-EOPNOTSUPP)
#define qcom_scm_io_reset() (-EOPNOTSUPP)
