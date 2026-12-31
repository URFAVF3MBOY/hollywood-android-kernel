#ifndef _HW_LINUX_MEM_BUF_H
#define _HW_LINUX_MEM_BUF_H
#include <linux/dma-buf.h>

static inline int mem_buf_dma_buf_copy_vmperm(struct dma_buf *dmabuf, int **vmids,
		int **perms, int *nr)
{
	*vmids = NULL;
	*perms = NULL;
	*nr = 0;
	return 0;
}

static inline bool mem_buf_dma_buf_exclusive_owner(struct dma_buf *dmabuf)
{
	return true;
}
#endif
