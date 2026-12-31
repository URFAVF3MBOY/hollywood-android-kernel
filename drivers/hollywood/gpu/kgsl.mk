K := $(srctree)/drivers/hollywood/kgsl

ccflags-y += -I$(srctree)/drivers/hollywood/compat -include linux/device.h -include $(srctree)/drivers/hollywood/gpu/kgsl.h
ccflags-y += -I$(K) -I$(K)/include/linux -I$(K)/include -I$(srctree)/drivers/devfreq

ccflags-y += -Wno-error -Wno-unused-function -Wno-missing-prototypes

obj-y += msm_kgsl.o

msm_kgsl-y = \
	kgsl.o \
	kgsl_bus.o \
	kgsl_drawobj.o \
	kgsl_events.o \
	kgsl_eventlog.o \
	kgsl_gmu_core.o \
	kgsl_ioctl.o \
	kgsl_mmu.o \
	kgsl_pwrctrl.o \
	kgsl_pwrscale.o \
	kgsl_regmap.o \
	kgsl_sharedmem.o \
	kgsl_snapshot.o \
	kgsl_timeline.o \
	kgsl_trace.o \
	kgsl_util.o \
	kgsl_vbo.o

msm_kgsl-$(CONFIG_COMPAT) += kgsl_compat.o
msm_kgsl-$(CONFIG_DEBUG_FS) += kgsl_debugfs.o
msm_kgsl-$(CONFIG_ARM_SMMU) += kgsl_iommu.o
msm_kgsl-$(CONFIG_SYNC_FILE) += kgsl_sync.o
msm_kgsl-$(CONFIG_HOLLYWOOD) += kgsl_pool.o
msm_kgsl-$(CONFIG_QCOM_KGSL_PROCESS_RECLAIM) += kgsl_reclaim.o

msm_kgsl-y += \
	adreno.o \
	adreno_a5xx.o \
	adreno_a5xx_perfcounter.o \
	adreno_a5xx_preempt.o \
	adreno_a5xx_ringbuffer.o \
	adreno_a5xx_snapshot.o \
	adreno_a6xx.o \
	adreno_a6xx_gmu.o \
	adreno_a6xx_gmu_snapshot.o \
	adreno_a6xx_hfi.o \
	adreno_a6xx_hwsched.o \
	adreno_a6xx_hwsched_hfi.o \
	adreno_a6xx_perfcounter.o \
	adreno_a6xx_preempt.o \
	adreno_a6xx_rgmu.o \
	adreno_a6xx_ringbuffer.o \
	adreno_a6xx_rpmh.o \
	adreno_a6xx_snapshot.o \
	adreno_cp_parser.o \
	adreno_dispatch.o \
	adreno_drawctxt.o \
	adreno_gen7.o \
	adreno_gen7_gmu.o \
	adreno_gen7_gmu_snapshot.o \
	adreno_gen7_hfi.o \
	adreno_gen7_hwsched.o \
	adreno_gen7_hwsched_hfi.o \
	adreno_gen7_perfcounter.o \
	adreno_gen7_preempt.o \
	adreno_gen7_ringbuffer.o \
	adreno_gen7_rpmh.o \
	adreno_gen7_snapshot.o \
	adreno_gen8.o \
	adreno_gen8_gmu.o \
	adreno_gen8_gmu_snapshot.o \
	adreno_gen8_hfi.o \
	adreno_gen8_hwsched.o \
	adreno_gen8_hwsched_hfi.o \
	adreno_gen8_perfcounter.o \
	adreno_gen8_preempt.o \
	adreno_gen8_ringbuffer.o \
	adreno_gen8_rpmh.o \
	adreno_gen8_snapshot.o \
	adreno_rpmh.o \
	adreno_hwsched.o \
	adreno_hwsched_snapshot.o \
	adreno_ioctl.o \
	adreno_perfcounter.o \
	adreno_ringbuffer.o \
	adreno_snapshot.o \
	adreno_sysfs.o \
	adreno_trace.o \
	governor_msm_adreno_tz.o \
	governor_gpubw_mon.o

msm_kgsl-$(CONFIG_COMPAT) += adreno_compat.o
msm_kgsl-$(CONFIG_DEBUG_FS) += adreno_debugfs.o adreno_profile.o
