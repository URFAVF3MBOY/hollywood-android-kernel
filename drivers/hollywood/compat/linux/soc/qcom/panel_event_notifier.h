#ifndef _HW_LINUX_SOC_QCOM_PANEL_EVENT_NOTIFIER_H
#define _HW_LINUX_SOC_QCOM_PANEL_EVENT_NOTIFIER_H
#include <linux/types.h>

struct drm_panel;

enum panel_event_notifier_tag {
	PANEL_EVENT_NOTIFICATION_NONE,
	PANEL_EVENT_NOTIFICATION_PRIMARY,
	PANEL_EVENT_NOTIFICATION_SECONDARY,
};

enum panel_event_notification_type {
	DRM_PANEL_EVENT_NONE,
	DRM_PANEL_EVENT_BLANK,
	DRM_PANEL_EVENT_UNBLANK,
	DRM_PANEL_EVENT_BLANK_LP,
	DRM_PANEL_EVENT_FPS_CHANGE,
};

struct panel_event_notification_data {
	u32 old_fps;
	u32 new_fps;
	bool early_trigger;
};

struct panel_event_notification {
	enum panel_event_notification_type notif_type;
	struct panel_event_notification_data notif_data;
	struct drm_panel *panel;
};

static inline void panel_event_notification_trigger(enum panel_event_notifier_tag tag,
		struct panel_event_notification *notification)
{
}
#endif
