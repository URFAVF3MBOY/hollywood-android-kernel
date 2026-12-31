#ifndef _HW_SOC_QCOM_SOCINFO_H
#define _HW_SOC_QCOM_SOCINFO_H
#include <linux/soc/qcom/socinfo.h>

#define SOCINFO_PART_GPU 1
#define SOCINFO_PCODE_UNKNOWN 0
#define SOCINFO_FC_W0 0xe1
#define SOCINFO_FC_SUBPART_RESERVE 0xf1
#define SOCINFO_FC_Y0 0xf1
#define SOCINFO_FC_INT_RESERVE 0x100

static inline int socinfo_get_feature_code(void) { return SOCINFO_FC_UNKNOWN; }
static inline int socinfo_get_pcode(void) { return SOCINFO_PCODE_UNKNOWN; }
static inline char *socinfo_get_partinfo_part_name(int part) { return NULL; }
static inline u32 socinfo_get_partinfo_chip_id(int part) { return 0; }
static inline u32 socinfo_get_partinfo_vulkan_id(int part) { return 0; }
#endif
