#include <linux/export.h>
#include <linux/of.h>
#include <linux/qcom-iommu-util.h>
#include <soc/qcom/of_common.h>
#include "../iommu/arm/arm-smmu/arm-smmu.h"

int qcom_iommu_get_context_bank_nr(struct iommu_domain *domain)
{
	struct arm_smmu_domain *d = container_of(domain, struct arm_smmu_domain, domain);

	return d->smmu ? d->cfg.cbndx : -EINVAL;
}
EXPORT_SYMBOL_GPL(qcom_iommu_get_context_bank_nr);

int qcom_iommu_get_asid_nr(struct iommu_domain *domain)
{
	struct arm_smmu_domain *d = container_of(domain, struct arm_smmu_domain, domain);

	return d->smmu ? d->cfg.asid : -EINVAL;
}
EXPORT_SYMBOL_GPL(qcom_iommu_get_asid_nr);

int of_fdt_get_ddrtype(void)
{
	struct device_node *np __free(device_node) = of_find_node_by_type(NULL, "memory");
	u32 type;

	if (!np || of_property_read_u32(np, "ddr_device_type", &type))
		return -ENOENT;

	return type;
}
EXPORT_SYMBOL_GPL(of_fdt_get_ddrtype);
