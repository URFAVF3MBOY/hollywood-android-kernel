#define CONFIG_DRM_MSM 1
#define CONFIG_DRM_MSM_SDE 1
#define CONFIG_DRM_MSM_DSI 1
#define CONFIG_DSI_PARSER 1
#define CONFIG_DRM_SDE_WB 1
#define CONFIG_DRM_MSM_REGISTER_LOGGING 1
#define CONFIG_DRM_SDE_EVTLOG_DEBUG 1
#define CONFIG_QCOM_MDSS_PLL 1

#include <linux/clk.h>
#include <linux/dma-mapping.h>
#include <linux/mutex.h>
#include <drm/drm_panel.h>

#define drm_atomic_state drm_atomic_commit
#define drm_atomic_state_init drm_atomic_commit_init
#define drm_atomic_state_alloc drm_atomic_commit_alloc
#define drm_atomic_state_clear drm_atomic_commit_clear
#define drm_atomic_state_get drm_atomic_commit_get
#define drm_atomic_state_put drm_atomic_commit_put
#define drm_atomic_state_default_clear drm_atomic_commit_default_clear
#define drm_atomic_state_default_release drm_atomic_commit_default_release

#define DMA_ATTR_DELAYED_UNMAP 0
#define DMA_ATTR_QTI_SMMU_PROXY_MAP 0


#define CLKFLAG_RETAIN_MEM 0
#define CLKFLAG_NORETAIN_MEM 1
#define qcom_clk_set_flags(clk, flags) do { } while (0)

static inline void drm_panel_init(struct drm_panel *panel, struct device *dev,
		const struct drm_panel_funcs *funcs, int connector_type)
{
	INIT_LIST_HEAD(&panel->list);
	INIT_LIST_HEAD(&panel->followers);
	mutex_init(&panel->follower_lock);
	kref_init(&panel->refcount);
	panel->dev = dev;
	panel->funcs = funcs;
	panel->connector_type = connector_type;
}

struct llcc_staling_mode_params {
	int staling_mode;
};

#define llcc_configure_staling_mode(slice, params) ((void)(params))
#define llcc_notif_staling_inc_counter(slice) do { } while (0)

#define qcom_scm_mem_protect_sd_ctrl(dev, addr, size, vmid) (-EOPNOTSUPP)

#define PART_DISPLAY 2
#define socinfo_get_part_info(part) (-EOPNOTSUPP)
#define socinfo_get_part_count(part) 0
#define socinfo_get_subpart_info(part, info, count) do { } while (0)
