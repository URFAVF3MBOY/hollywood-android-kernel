#ifndef _HW_LINUX_QCOM_IOMMU_UTIL_H
#define _HW_LINUX_QCOM_IOMMU_UTIL_H
#include <linux/qcom-io-pgtable.h>
#include <linux/adreno-smmu-priv.h>
#include <linux/iommu.h>

enum sid_switch_direction { SID_ACQUIRE, SID_RELEASE };

#define QCOM_IOMMU_FAULT_MODEL_NON_FATAL BIT(0)
#define QCOM_IOMMU_FAULT_MODEL_NO_CFRE BIT(1)
#define QCOM_IOMMU_FAULT_MODEL_NO_STALL BIT(2)
#define QCOM_IOMMU_FAULT_MODEL_HUPCF BIT(3)

#define qcom_iommu_set_fault_handler iommu_set_fault_handler

int qcom_iommu_get_context_bank_nr(struct iommu_domain *domain);
int qcom_iommu_get_asid_nr(struct iommu_domain *domain);

static inline int qcom_iommu_sid_switch(struct device *dev, enum sid_switch_direction dir)
{
	return -EOPNOTSUPP;
}

static inline int qcom_iommu_enable_s1_translation(struct iommu_domain *domain)
{
	return 0;
}

static inline int qcom_iommu_set_fault_model(struct iommu_domain *domain, int model)
{
	return 0;
}

static inline int qcom_iommu_set_secure_vmid(struct iommu_domain *domain, int vmid)
{
	return -EOPNOTSUPP;
}

static inline void qcom_skip_tlb_management(struct device *dev, bool skip)
{
}

#define IOMMU_FAULT_TRANSLATION (1 << 2)
#define IOMMU_FAULT_PERMISSION (1 << 3)
#define IOMMU_FAULT_EXTERNAL (1 << 4)
#define IOMMU_FAULT_TRANSACTION_STALLED (1 << 5)
#define IOMMU_SYS_CACHE_NWA 0
#define IO_PGTABLE_QUIRK_QCOM_USE_LLC_NWA 0
#endif
