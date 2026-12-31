// SPDX-License-Identifier: GPL-2.0-only

#include <linux/io.h>
#include <linux/module.h>

static unsigned long base;
static unsigned int count = 1;

static int peek_set(const char *val, const struct kernel_param *kp)
{
	unsigned long addr;
	unsigned int data;
	void __iomem *p;
	int n;

	n = sscanf(val, "%lx w %x", &addr, &data);
	if (n < 1)
		return -EINVAL;

	if (n == 2) {
		p = ioremap(addr, 4);
		if (!p)
			return -ENOMEM;
		writel(data, p);
		iounmap(p);
		return 0;
	}

	base = addr;
	if (sscanf(val, "%lx %u", &addr, &count) != 2)
		count = 1;
	count = min(count, 256U);
	return 0;
}

static int peek_get(char *buf, const struct kernel_param *kp)
{
	void __iomem *p;
	int len = 0;
	int i;

	p = ioremap(base, count * 4);
	if (!p)
		return -ENOMEM;
	for (i = 0; i < count; i++)
		len += scnprintf(buf + len, PAGE_SIZE - len, "%08x%c", readl(p + i * 4),
				 i % 8 == 7 || i == count - 1 ? '\n' : ' ');
	iounmap(p);
	return len;
}

static const struct kernel_param_ops peek_ops = {
	.set = peek_set,
	.get = peek_get,
};
module_param_cb(peek, &peek_ops, NULL, 0600);
