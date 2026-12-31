#ifndef _HW_LINUX_QTEE_SHMBRIDGE_H
#define _HW_LINUX_QTEE_SHMBRIDGE_H
#include <linux/errno.h>
#include <linux/gfp.h>
#include <linux/mm.h>
#include <linux/types.h>
#include <asm/cacheflush.h>

struct qtee_shm {
	phys_addr_t paddr;
	void *vaddr;
	size_t size;
};

static inline bool qtee_shmbridge_is_enabled(void)
{
	return false;
}

static inline int qtee_shmbridge_allocate_shm(size_t size, struct qtee_shm *shm)
{
	if (!size)
		return -EINVAL;
	shm->vaddr = alloc_pages_exact(size, GFP_KERNEL | GFP_DMA32 | __GFP_ZERO);
	if (!shm->vaddr)
		return -ENOMEM;
	shm->paddr = virt_to_phys(shm->vaddr);
	shm->size = size;
	return 0;
}

static inline void qtee_shmbridge_free_shm(struct qtee_shm *shm)
{
	if (IS_ERR_OR_NULL(shm) || !shm->vaddr)
		return;
	free_pages_exact(shm->vaddr, shm->size);
	shm->vaddr = NULL;
}

static inline void qtee_shmbridge_flush_shm_buf(struct qtee_shm *shm)
{
	if (shm && shm->vaddr)
		dcache_clean_inval_poc((unsigned long)shm->vaddr,
				       (unsigned long)shm->vaddr + shm->size);
}

static inline void qtee_shmbridge_inv_shm_buf(struct qtee_shm *shm)
{
	if (shm && shm->vaddr)
		dcache_inval_poc((unsigned long)shm->vaddr,
				 (unsigned long)shm->vaddr + shm->size);
}

static inline int qtee_shmbridge_query(phys_addr_t paddr)
{
	return 0;
}

static inline int qtee_shmbridge_register(phys_addr_t paddr, size_t size, u32 *vmids,
					  u32 *perms, u32 nr, u32 tz_perm, u64 *handle)
{
	*handle = 0;
	return 0;
}

static inline int qtee_shmbridge_deregister(u64 handle)
{
	return 0;
}
#endif
