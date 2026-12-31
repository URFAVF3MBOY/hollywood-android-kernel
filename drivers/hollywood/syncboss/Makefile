ccflags-y += -DCONFIG_SYNCBOSS_STANDALONE
ccflags-y += -I$(src) -I$(src)/../compat -I$(src)/../compat/uapi

obj-y += miscfifo.o syncboss_spi.o swd.o
obj-y += syncboss_powerstate.o syncboss_miscfifo.o syncboss_timesync.o

syncboss_spi-y := syncboss_spi_core.o syncboss_sequence_number.o syncboss_spi_sysfs.o
syncboss_spi-y += syncboss_devfs_clients.o syncboss_debugfs.o
