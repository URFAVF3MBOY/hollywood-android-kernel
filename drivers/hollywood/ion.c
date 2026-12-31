// SPDX-License-Identifier: GPL-2.0-only

#include <linux/dma-buf.h>
#include <linux/dma-heap.h>
#include <linux/fcntl.h>
#include <linux/init.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/uaccess.h>

#define ION_SYSTEM_HEAP_ID	25
#define ION_FLAG_CACHED		BIT(0)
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

static long ion_alloc(void __user *arg)
{
	struct ion_allocation_data data;
	struct dma_heap *heap;
	struct dma_buf *buf;
	int fd;

	if (copy_from_user(&data, arg, sizeof(data)))
		return -EFAULT;
	if (!data.len)
		return -EINVAL;
	if (!(data.heap_id_mask & BIT(ION_SYSTEM_HEAP_ID)) ||
	    data.flags & (ION_FLAG_SECURE | ION_FLAGS_CP_MASK))
		return -ENODEV;

	heap = dma_heap_find(data.flags & ION_FLAG_CACHED ? "system" : "system-uncached");
	if (!heap)
		return -ENODEV;

	buf = dma_heap_buffer_alloc(heap, data.len, O_RDWR | O_CLOEXEC, 0);
	dma_heap_put(heap);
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

static long ion_query(void __user *arg)
{
	struct ion_heap_data heap = {
		.name = "system",
		.heap_id = ION_SYSTEM_HEAP_ID,
	};
	struct ion_heap_query query;

	if (copy_from_user(&query, arg, sizeof(query)))
		return -EFAULT;
	if (query.reserved0 || query.reserved1 || query.reserved2)
		return -EINVAL;
	if (query.heaps) {
		if (!query.cnt)
			return -EINVAL;
		if (copy_to_user(u64_to_user_ptr(query.heaps), &heap, sizeof(heap)))
			return -EFAULT;
	}

	query.cnt = 1;
	return copy_to_user(arg, &query, sizeof(query)) ? -EFAULT : 0;
}

static long ion_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	switch (cmd) {
	case ION_IOC_ALLOC:
		return ion_alloc((void __user *)arg);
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
