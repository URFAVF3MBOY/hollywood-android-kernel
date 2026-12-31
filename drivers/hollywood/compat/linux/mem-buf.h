#ifndef _HW_LINUX_MEM_BUF_H
#define _HW_LINUX_MEM_BUF_H
#include <linux/dma-buf.h>
#include <linux/slab.h>
#include <soc/qcom/secure_buffer.h>

int ion_buf_get_flags(struct dma_buf *dmabuf, unsigned long *flags);

static inline int mem_buf_dma_buf_copy_vmperm(struct dma_buf *dmabuf, int **vmids,
		int **perms, int *nr)
{
	unsigned long flags = 0;

	*vmids = NULL;
	*perms = NULL;
	*nr = 0;
	ion_buf_get_flags(dmabuf, &flags);
	if (!(flags & BIT(31)) || !(flags & BIT(19)))
		return 0;
	*vmids = kmalloc(sizeof(int), GFP_KERNEL);
	*perms = kmalloc(sizeof(int), GFP_KERNEL);
	if (!*vmids || !*perms) {
		kfree(*vmids);
		kfree(*perms);
		return -ENOMEM;
	}
	**vmids = VMID_CP_PIXEL;
	**perms = PERM_READ | PERM_WRITE;
	*nr = 1;
	return 0;
}

static inline bool mem_buf_dma_buf_exclusive_owner(struct dma_buf *dmabuf)
{
	return true;
}

static inline int mem_buf_dma_buf_set_destructor(struct dma_buf *dmabuf,
		int (*dtor)(void *), void *data)
{
	return 0;
}
#endif
