#ifndef _HW_LINUX_PINCTRL_QCOM_PINCTRL_H
#define _HW_LINUX_PINCTRL_QCOM_PINCTRL_H
#include <linux/ioport.h>

static inline bool msm_gpio_get_pin_address(unsigned int gpio, struct resource *res)
{
	return false;
}
#endif
