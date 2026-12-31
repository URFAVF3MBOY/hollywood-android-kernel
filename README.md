# hollywood-android-kernel

newest android kernel under quest os on the quest 2, base is google's `android18-7.3`

not done, right now it only builds a test image with a usb shell. storage is read only in it, only tested on a headset with 2.5v ufs 3.1

```
fastboot boot boot.img
```

don't flash it

`scripts/questos.py` makes a ramdisk that starts quest os with an empty /data in ram, needs your own stock boot.img

shell is on the usb serial port, it reboots by itself after 10 min unless you `touch /run/stay`, or if it gets too hot

drivers come from meta's v2.10 source

end goal is one boot.img you can flash with a kernel flasher, every fix goes in the kernel or dtb, nothing in system or vendor. the `questos` folder is only for testing

- [x] test image
- [x] boots, screen and usb work
- [x] usb shell
- [x] storage, read only
- [x] quest os starts up to system_server, no screen
- [ ] ion, thermal names, backlight, syncboss
- [ ] battery, fan
- [ ] display, gpu
- [ ] wifi, tracking, audio
- [ ] quest os

once it boots into android properly: `main` stays plain, `kernelsu` gets kernelsu built in
