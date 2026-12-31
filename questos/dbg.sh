if [ "$1" != in ]; then
  cd /dbg
  mkdir proc sys dev
  ln -s . dbg
  mount -t proc proc proc
  mount -t sysfs sysfs sys
  mount -t tmpfs tmpfs dev
  mount -t configfs configfs sys/kernel/config
  mount -o move /dbg /
  exec ./bin/busybox chroot . /bin/sh /dbg.sh in
fi
export PATH=/bin
mdev -s
log() { echo "hollywood: $*" > /dev/kmsg; }
touch /dbg/ready
for p in /sys/devices/system/cpu/cpufreq/policy*; do
  echo powersave > $p/scaling_governor
done

( sleep 900; [ -e /dbg/stay ] || reboot -f ) &
( while sleep 5; do
  for z in /sys/class/thermal/thermal_zone*/temp; do
    t=$(cat $z 2> /dev/null)
    [ "${t:-0}" -gt 88000 ] && { log "too hot"; reboot -f; }
  done
done ) &

( R=/proc/1/root
while [ ! -e /dbg/go ]; do
  sleep 0.05
done
n=0
while [ ! -e $R/init.environ.rc ] || [ ! -e $R/vendor/etc/fstab.hollywood ]; do
  sleep 0.02
  n=$((n + 1))
  [ $n -gt 3000 ] && { log "no quest os"; exit; }
done
mkdir -p $R/dev/.dbg
cp /dbg/fstab.stage2 $R/dev/.dbg/fstab
echo > $R/dev/.dbg/empty
cp /dbg/bin/busybox $R/dev/.dbg/busybox
in1() { nsenter -t 1 -m -r /dev/.dbg/busybox "$@" 2> /dev/kmsg; }
in1 mount -t tmpfs -o mode=0755 tmpfs /metadata
in1 mount -o bind /dev/.dbg/fstab /vendor/etc/fstab.hollywood
in1 mount -o bind /dev/.dbg/empty /vendor/etc/fstab.persist
if ! cmp -s /dbg/fstab.stage2 $R/vendor/etc/fstab.hollywood; then
  log "fstab swap failed"
  reboot -f
  echo b > /proc/sysrq-trigger
fi
log "fstab swapped" ) &

UDC=
while [ -z "$UDC" ]; do
  UDC=$(ls /sys/class/udc | head -n 1)
  sleep 0.2
done
G=/sys/kernel/config/usb_gadget/dbg
mkdir -p $G
cd $G
echo 0x1d6b > idVendor
echo 0x0104 > idProduct
mkdir -p strings/0x409 configs/c.1 functions/acm.usb0
echo hollywood > strings/0x409/product
echo hollywood > strings/0x409/serialnumber
ln -s functions/acm.usb0 configs/c.1/
echo "$UDC" > UDC
cd /
log "usb on $UDC"

while true; do
  [ -c /dev/ttyGS0 ] || mknod /dev/ttyGS0 c $(sed 's/:/ /' /sys/class/tty/ttyGS0/dev)
  setsid sh -c 'exec sh -i < /dev/ttyGS0 > /dev/ttyGS0 2>&1'
  sleep 1
done
