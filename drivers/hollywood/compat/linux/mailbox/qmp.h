#ifndef _HW_LINUX_MAILBOX_QMP_H
#define _HW_LINUX_MAILBOX_QMP_H
#include <linux/types.h>

struct qmp_pkt {
	size_t size;
	void *data;
};
#endif
