// SPDX-License-Identifier: GPL-2.0-only

#include <linux/cma.h>
#include <linux/dma-buf.h>
#include <linux/dma-map-ops.h>
#include <linux/dma-mapping.h>
#include <linux/fcntl.h>
#include <linux/firmware/qcom/qcom_scm.h>
#include <linux/highmem.h>
#include <linux/init.h>
#include <linux/iommu.h>
#include <linux/miscdevice.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/scatterlist.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <asm/cacheflush.h>

struct dma_buf *ion_alloc(size_t len, unsigned int heap_id_mask, unsigned int flags);
int ion_buf_get_flags(struct dma_buf *dmabuf, unsigned long *flags);
int ion_sync_range(struct dma_buf *d, size_t off, size_t len, bool for_device);

#define ION_SECURE_HEAP_ID	9
#define ION_QSECOM_TA_HEAP_ID	19
#define ION_SYSTEM_HEAP_ID	25
#define ION_USER_CONTIG_HEAP_ID	26
#define ION_QSECOM_HEAP_ID	27
#define ION_CONTIG_HEAPS	(BIT(ION_QSECOM_TA_HEAP_ID) | \
				 BIT(ION_USER_CONTIG_HEAP_ID) | \
				 BIT(ION_QSECOM_HEAP_ID))
#define ION_FLAG_CACHED		BIT(0)
#define ION_FLAG_CP_PIXEL	BIT(19)
#define ION_FLAG_CP_NON_PIXEL	BIT(20)
#define ION_FLAG_SECURE		BIT(31)
#define ION_FLAGS_CP_MASK	0x6ffe0000

struct ion_allocation_data {
	__u64 len;
	__u32 heap_id_mask;
	__u32 flags;
	__u32 fd;
	__u32 unused;
};

struct ion_heap_data {
	char name[32];
	__u32 type;
	__u32 heap_id;
	__u32 reserved[3];
};

struct ion_heap_query {
	__u32 cnt;
	__u32 reserved0;
	__u64 heaps;
	__u32 reserved1;
	__u32 reserved2;
};

#define ION_IOC_ALLOC		_IOWR('I', 0, struct ion_allocation_data)
#define ION_IOC_HEAP_QUERY	_IOWR('I', 8, struct ion_heap_query)

struct ion_buffer {
	size_t size;
	bool cached;
	bool contig;
	unsigned int flags;
	u32 vmid;
	unsigned long assigned;
	struct page **pages;
	unsigned long nr_pages;
	struct mutex lock;
	struct list_head maps;
	unsigned int users;
	void *vaddr;
	int vmap_count;
};

struct ion_map {
	struct device *dev;
	struct sg_table sgt;
	struct list_head node;
	bool io_coherent;
};

static const unsigned int ion_orders[] = { 8, 4, 0 };

static bool ion_is_dsp(struct device *dev)
{
	return dev->of_node &&
	       of_device_is_compatible(dev->of_node, "qcom,fastrpc-compute-cb");
}

static bool ion_make_io_coherent(struct device *dev, struct sg_table *sgt, size_t size)
{
	struct iommu_domain *dom = iommu_get_domain_for_dev(dev);
	dma_addr_t iova;
	ssize_t mapped;

	if (!dom || sgt->nents != 1)
		return false;
	iova = sg_dma_address(sgt->sgl);
	if (iommu_unmap(dom, iova, size) != size)
		return false;
	mapped = iommu_map_sg(dom, iova, sgt->sgl, sgt->orig_nents,
			      IOMMU_READ | IOMMU_WRITE | IOMMU_CACHE, GFP_KERNEL);
	if (mapped == size)
		return true;
	if (mapped > 0)
		iommu_unmap(dom, iova, mapped);
	iommu_map_sg(dom, iova, sgt->sgl, sgt->orig_nents,
		     IOMMU_READ | IOMMU_WRITE, GFP_KERNEL);
	return false;
}

static struct ion_map *ion_map_new(struct ion_buffer *b, struct device *dev)
{
	struct ion_map *m = kzalloc(sizeof(*m), GFP_KERNEL);
	int ret;

	if (!m)
		return ERR_PTR(-ENOMEM);
	ret = sg_alloc_table_from_pages(&m->sgt, b->pages, b->nr_pages, 0, b->size, GFP_KERNEL);
	if (ret)
		goto free;
	ret = dma_map_sgtable(dev, &m->sgt, DMA_BIDIRECTIONAL,
			      b->cached ? 0 : DMA_ATTR_SKIP_CPU_SYNC);
	if (ret)
		goto table;
	m->dev = get_device(dev);
	return m;
table:
	sg_free_table(&m->sgt);
free:
	kfree(m);
	return ERR_PTR(ret);
}

static void ion_map_free(struct ion_map *m, unsigned long attrs)
{
	dma_unmap_sgtable(m->dev, &m->sgt, DMA_BIDIRECTIONAL, attrs);
	sg_free_table(&m->sgt);
	put_device(m->dev);
	kfree(m);
}

static struct sg_table *ion_map_dma(struct dma_buf_attachment *a, enum dma_data_direction dir)
{
	struct ion_buffer *b = a->dmabuf->priv;
	struct sg_table *sgt;
	struct ion_map *m;

	mutex_lock(&b->lock);
	if (ion_is_dsp(a->dev)) {
		list_for_each_entry(m, &b->maps, node)
			if (m->dev == a->dev)
				goto out;
	}
	m = ion_map_new(b, a->dev);
	if (IS_ERR(m)) {
		sgt = ERR_CAST(m);
		goto unlock;
	}
	if (ion_is_dsp(a->dev)) {
		if (b->cached)
			m->io_coherent = ion_make_io_coherent(a->dev, &m->sgt, b->size);
		list_add(&m->node, &b->maps);
	} else {
		INIT_LIST_HEAD(&m->node);
	}
	if (!m->io_coherent)
		b->users++;
out:
	sgt = &m->sgt;
unlock:
	mutex_unlock(&b->lock);
	return sgt;
}

static void ion_unmap_dma(struct dma_buf_attachment *a, struct sg_table *t,
			  enum dma_data_direction dir)
{
	struct ion_buffer *b = a->dmabuf->priv;

	if (ion_is_dsp(a->dev))
		return;
	mutex_lock(&b->lock);
	b->users--;
	mutex_unlock(&b->lock);
	ion_map_free(container_of(t, struct ion_map, sgt),
		     b->cached ? 0 : DMA_ATTR_SKIP_CPU_SYNC);
}

static void ion_sync_pages(struct ion_buffer *b, size_t off, size_t len, bool for_device)
{
	while (len) {
		size_t po = offset_in_page(off), n = min_t(size_t, len, PAGE_SIZE - po);
		unsigned long va = (unsigned long)page_address(b->pages[off >> PAGE_SHIFT]) + po;

		if (for_device)
			dcache_clean_poc(va, va + n);
		else
			dcache_inval_poc(va, va + n);
		off += n;
		len -= n;
	}
}

static int ion_cpu_access(struct dma_buf *d, enum dma_data_direction dir,
			  size_t off, size_t len, bool begin)
{
	struct ion_buffer *b = d->priv;
	bool mapped;

	if (!b->cached || off >= b->size)
		return 0;
	mutex_lock(&b->lock);
	mapped = b->users;
	mutex_unlock(&b->lock);
	if (mapped && !(begin && dir == DMA_TO_DEVICE))
		ion_sync_pages(b, off, min(len, b->size - off), !begin);
	return 0;
}

static int ion_begin_cpu(struct dma_buf *d, enum dma_data_direction dir)
{
	return ion_cpu_access(d, dir, 0, d->size, true);
}

static int ion_end_cpu(struct dma_buf *d, enum dma_data_direction dir)
{
	return ion_cpu_access(d, dir, 0, d->size, false);
}

static int ion_begin_cpu_partial(struct dma_buf *d, enum dma_data_direction dir,
				 unsigned int off, unsigned int len)
{
	return ion_cpu_access(d, dir, off, len, true);
}

static int ion_end_cpu_partial(struct dma_buf *d, enum dma_data_direction dir,
			       unsigned int off, unsigned int len)
{
	return ion_cpu_access(d, dir, off, len, false);
}

static int ion_mmap(struct dma_buf *d, struct vm_area_struct *vma)
{
	struct ion_buffer *b = d->priv;
	unsigned long first = vma->vm_pgoff, n = vma_pages(vma);

	if (b->vmid || first + n > b->nr_pages)
		return -EINVAL;
	if (!b->cached)
		vma->vm_page_prot = pgprot_writecombine(vma->vm_page_prot);
	return vm_map_pages_zero(vma, b->pages + first, n);
}

static int ion_vmap(struct dma_buf *d, struct iosys_map *map)
{
	struct ion_buffer *b = d->priv;
	int ret = 0;

	if (b->vmid)
		return -EPERM;
	mutex_lock(&b->lock);
	if (!b->vmap_count) {
		b->vaddr = vmap(b->pages, b->nr_pages, VM_MAP,
				b->cached ? PAGE_KERNEL : pgprot_writecombine(PAGE_KERNEL));
		if (!b->vaddr)
			ret = -ENOMEM;
	}
	if (!ret) {
		b->vmap_count++;
		iosys_map_set_vaddr(map, b->vaddr);
	}
	mutex_unlock(&b->lock);
	return ret;
}

static void ion_vunmap(struct dma_buf *d, struct iosys_map *map)
{
	struct ion_buffer *b = d->priv;

	mutex_lock(&b->lock);
	if (!--b->vmap_count) {
		vunmap(b->vaddr);
		b->vaddr = NULL;
	}
	mutex_unlock(&b->lock);
}

static unsigned long ion_run(struct ion_buffer *b, unsigned long i, unsigned long end)
{
	unsigned long n = 1;

	while (i + n < end && page_to_pfn(b->pages[i + n]) == page_to_pfn(b->pages[i]) + n)
		n++;
	return n;
}

static int ion_protect(struct ion_buffer *b)
{
	struct qcom_scm_vmperm perm = { b->vmid, QCOM_SCM_PERM_RW };
	u64 src;
	int ret;

	while (b->assigned < b->nr_pages) {
		unsigned long n = ion_run(b, b->assigned, b->nr_pages);

		src = BIT_ULL(QCOM_SCM_VMID_HLOS);
		ret = qcom_scm_assign_mem(page_to_phys(b->pages[b->assigned]),
					  n << PAGE_SHIFT, &src, &perm, 1);
		if (ret)
			return ret;
		b->assigned += n;
	}
	return 0;
}

static bool ion_unprotect(struct ion_buffer *b)
{
	struct qcom_scm_vmperm perm = { QCOM_SCM_VMID_HLOS, QCOM_SCM_PERM_RWX };
	unsigned long i, n;
	u64 src;

	for (i = 0; i < b->assigned; i += n) {
		n = ion_run(b, i, b->assigned);
		src = BIT_ULL(b->vmid);
		if (qcom_scm_assign_mem(page_to_phys(b->pages[i]), n << PAGE_SHIFT, &src, &perm, 1))
			return false;
	}
	return true;
}

static void ion_buffer_free(struct ion_buffer *b)
{
	unsigned long i;

	if (WARN_ON(b->assigned && !ion_unprotect(b)))
		return;
	if (b->contig && b->nr_pages)
		cma_release(dev_get_cma_area(NULL), b->pages[0], b->nr_pages);
	else
		for (i = 0; i < b->nr_pages; i++)
			__free_page(b->pages[i]);
	kvfree(b->pages);
	kfree(b);
}

static void ion_release(struct dma_buf *d)
{
	struct ion_buffer *b = d->priv;
	struct ion_map *m, *tmp;

	list_for_each_entry_safe(m, tmp, &b->maps, node)
		ion_map_free(m, DMA_ATTR_SKIP_CPU_SYNC);
	ion_buffer_free(b);
}

static const struct dma_buf_ops ion_buf_ops = {
	.map_dma_buf = ion_map_dma,
	.unmap_dma_buf = ion_unmap_dma,
	.begin_cpu_access = ion_begin_cpu,
	.end_cpu_access = ion_end_cpu,
	.begin_cpu_access_partial = ion_begin_cpu_partial,
	.end_cpu_access_partial = ion_end_cpu_partial,
	.mmap = ion_mmap,
	.vmap = ion_vmap,
	.vunmap = ion_vunmap,
	.release = ion_release,
};

static int ion_fill_contig(struct ion_buffer *b, unsigned long total)
{
	struct cma *cma = dev_get_cma_area(NULL);
	struct page *page;
	unsigned long i;

	if (!cma)
		return -ENODEV;
	page = cma_alloc(cma, total, min_t(unsigned int, get_order(b->size), CONFIG_CMA_ALIGNMENT), false);
	if (!page)
		return -ENOMEM;
	for (i = 0; i < total; i++) {
		clear_highpage(page + i);
		b->pages[i] = page + i;
	}
	b->nr_pages = total;
	return 0;
}

static int ion_fill(struct ion_buffer *b, unsigned long total)
{
	unsigned int o = 0;

	if (b->contig)
		return ion_fill_contig(b, total);

	while (b->nr_pages < total) {
		unsigned int order = ion_orders[o], i;
		gfp_t gfp = GFP_KERNEL | __GFP_ZERO;
		struct page *page;

		if (total - b->nr_pages < 1UL << order) {
			o++;
			continue;
		}
		if (order)
			gfp = (gfp | __GFP_NOWARN | __GFP_NORETRY) & ~__GFP_DIRECT_RECLAIM;
		page = alloc_pages(gfp, order);
		if (!page) {
			if (!order)
				return -ENOMEM;
			o++;
			continue;
		}
		if (order)
			split_page(page, order);
		for (i = 0; i < 1U << order; i++)
			b->pages[b->nr_pages++] = page + i;
	}
	return 0;
}

struct dma_buf *ion_alloc(size_t len, unsigned int heap_id_mask, unsigned int flags)
{
	DEFINE_DMA_BUF_EXPORT_INFO(info);
	struct ion_buffer *b;
	struct dma_buf *d;
	unsigned long total;
	u32 vmid = 0;

	if (!len || PAGE_ALIGN(len) < len)
		return ERR_PTR(-EINVAL);
	total = PAGE_ALIGN(len) >> PAGE_SHIFT;
	if (total > totalram_pages() / 2)
		return ERR_PTR(-ENOMEM);
	if (heap_id_mask == BIT(ION_SECURE_HEAP_ID) && flags & ION_FLAG_SECURE) {
		if ((flags & ION_FLAGS_CP_MASK) == ION_FLAG_CP_PIXEL)
			vmid = QCOM_SCM_VMID_CP_PIXEL;
		else if ((flags & ION_FLAGS_CP_MASK) == ION_FLAG_CP_NON_PIXEL)
			vmid = QCOM_SCM_VMID_CP_NON_PIXEL;
		if (!vmid || flags & ION_FLAG_CACHED)
			return ERR_PTR(-EINVAL);
	} else if (!(heap_id_mask & (BIT(ION_SYSTEM_HEAP_ID) | ION_CONTIG_HEAPS)) ||
		   flags & (ION_FLAG_SECURE | ION_FLAGS_CP_MASK)) {
		return ERR_PTR(-ENODEV);
	}

	b = kzalloc(sizeof(*b), GFP_KERNEL);
	if (!b)
		return ERR_PTR(-ENOMEM);
	b->size = PAGE_ALIGN(len);
	b->cached = flags & ION_FLAG_CACHED;
	b->flags = flags;
	b->vmid = vmid;
	b->contig = !vmid && !(heap_id_mask & BIT(ION_SYSTEM_HEAP_ID));
	mutex_init(&b->lock);
	INIT_LIST_HEAD(&b->maps);
	b->pages = kvmalloc_array(total, sizeof(*b->pages), GFP_KERNEL);
	if (!b->pages || ion_fill(b, total)) {
		ion_buffer_free(b);
		return ERR_PTR(-ENOMEM);
	}
	if (!b->cached)
		ion_sync_pages(b, 0, b->size, true);
	if (vmid && ion_protect(b)) {
		ion_buffer_free(b);
		return ERR_PTR(-EIO);
	}

	info.exp_name = "ion";
	info.ops = &ion_buf_ops;
	info.size = b->size;
	info.flags = O_RDWR | O_CLOEXEC;
	info.priv = b;
	d = dma_buf_export(&info);
	if (IS_ERR(d))
		ion_buffer_free(b);
	return d;
}
EXPORT_SYMBOL_GPL(ion_alloc);

int ion_buf_get_flags(struct dma_buf *dmabuf, unsigned long *flags)
{
	if (dmabuf->ops == &ion_buf_ops)
		*flags = ((struct ion_buffer *)dmabuf->priv)->flags;
	else
		*flags = strcmp(dmabuf->exp_name, "system-uncached") ? ION_FLAG_CACHED : 0;
	return 0;
}
EXPORT_SYMBOL_GPL(ion_buf_get_flags);

int ion_sync_range(struct dma_buf *d, size_t off, size_t len, bool for_device)
{
	struct ion_buffer *b;
	bool coherent = false;
	struct ion_map *m;

	if (d->ops != &ion_buf_ops)
		return -EINVAL;
	b = d->priv;
	if (!b->cached || off >= b->size)
		return 0;
	mutex_lock(&b->lock);
	list_for_each_entry(m, &b->maps, node)
		coherent |= m->io_coherent;
	mutex_unlock(&b->lock);
	if (!coherent)
		ion_sync_pages(b, off, min(len, b->size - off), for_device);
	return 0;
}
EXPORT_SYMBOL_GPL(ion_sync_range);

static long ion_ioctl_alloc(void __user *arg)
{
	struct ion_allocation_data data;
	struct dma_buf *buf;
	int fd;

	if (copy_from_user(&data, arg, sizeof(data)))
		return -EFAULT;

	buf = ion_alloc(data.len, data.heap_id_mask, data.flags);
	if (IS_ERR(buf))
		return PTR_ERR(buf);

	fd = get_unused_fd_flags(O_CLOEXEC);
	if (fd < 0) {
		dma_buf_put(buf);
		return fd;
	}

	data.fd = fd;
	if (copy_to_user(arg, &data, sizeof(data))) {
		put_unused_fd(fd);
		dma_buf_put(buf);
		return -EFAULT;
	}

	fd_install(fd, buf->file);
	return 0;
}

static const struct ion_heap_data ion_heaps[] = {
	{ .name = "system", .heap_id = ION_SYSTEM_HEAP_ID },
	{ .name = "qsecom", .type = 4, .heap_id = ION_QSECOM_HEAP_ID },
	{ .name = "qsecom_ta", .type = 4, .heap_id = ION_QSECOM_TA_HEAP_ID },
	{ .name = "user_contig", .type = 4, .heap_id = ION_USER_CONTIG_HEAP_ID },
};

static long ion_query(void __user *arg)
{
	struct ion_heap_query query;

	if (copy_from_user(&query, arg, sizeof(query)))
		return -EFAULT;
	if (query.reserved0 || query.reserved1 || query.reserved2)
		return -EINVAL;
	if (query.heaps) {
		if (!query.cnt)
			return -EINVAL;
		query.cnt = min_t(__u32, query.cnt, ARRAY_SIZE(ion_heaps));
		if (copy_to_user(u64_to_user_ptr(query.heaps), ion_heaps,
				 query.cnt * sizeof(ion_heaps[0])))
			return -EFAULT;
	} else {
		query.cnt = ARRAY_SIZE(ion_heaps);
	}

	return copy_to_user(arg, &query, sizeof(query)) ? -EFAULT : 0;
}

static long ion_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	switch (cmd) {
	case ION_IOC_ALLOC:
		return ion_ioctl_alloc((void __user *)arg);
	case ION_IOC_HEAP_QUERY:
		return ion_query((void __user *)arg);
	default:
		return -ENOTTY;
	}
}

static const struct file_operations ion_fops = {
	.owner = THIS_MODULE,
	.unlocked_ioctl = ion_ioctl,
	.compat_ioctl = compat_ptr_ioctl,
};

static struct miscdevice ion_dev = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "ion",
	.mode = 0664,
	.fops = &ion_fops,
};
builtin_misc_device(ion_dev);
