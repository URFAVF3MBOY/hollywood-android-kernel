S := $(srctree)/drivers/hollywood/sec

ccflags-y += -I$(srctree)/drivers/hollywood/compat -DCONFIG_QSEECOM=1 -DSHA256_DIGEST_LENGTH=32
ccflags-y += -I$(S) -I$(S)/linux -I$(S)/include -I$(S)/include/uapi -I$(S)/include/uapi/linux

ccflags-y += -Wno-error -Wno-unused-function -Wno-missing-prototypes

obj-y += qseecom/qseecom.o
obj-$(CONFIG_COMPAT) += qseecom/qseecom_32bit_impl.o
