一个简单劫持输入设备并转发到一个虚拟设备与同步一些状态的小工具, 目前仅支持键盘设备, 后续可能会添加其他功能, 主要看我有没有需求吧
毕竟这个工具就是为了我的黑爵键盘无法在2.4G模式下, 桌面中无法正常使用的问题

我不知道这个工具的具体处理延迟, 因为我懒得测试

目前支持的使用方法(需在root权限下运行):
```shell
evsend -input device_path
evsend --input device_path

evsend -h
evsend -help
evsend --help
```

`volume.c` 文件由deepseek-pro编写, 仅捕获并转发 `KEY_VOLUMEUP` 和 `KEY_VOLUMEDOWN` 事件
用来解决 `KEY_VOLUMEUP` 和 `KEY_VOLUMEDOWN` 事件和键盘的其他事件没有被注册到同一设备的情况

使用方法：
```shell
# 使用evtest查找设备的名称和event编号如 `/dev/input/event3`
evtest


# 输出类似
# lrwxrwxrwx 1 root root  9  9月 2日 13:20 usb-HFD_HS_USB_Dongle-event-if02 -> ../event5
# lrwxrwxrwx 1 root root  9  9月 2日 13:20 usb-HFD_HS_USB_Dongle-event-kbd -> ../event3
# lrwxrwxrwx 1 root root 13  9月 2日 13:20 usb-HFD_HS_USB_Dongle-hidraw -> ../../hidraw0
# lrwxrwxrwx 1 root root  9  9月 2日 13:20 usb-HFD_HS_USB_Dongle-if01-event-mouse -> ../event4
# lrwxrwxrwx 1 root root 13  9月 2日 13:20 usb-HFD_HS_USB_Dongle-if01-hidraw -> ../../hidraw1
# lrwxrwxrwx 1 root root  9  9月 2日 13:20 usb-HFD_HS_USB_Dongle-if01-mouse -> ../mouse0
# lrwxrwxrwx 1 root root 13  9月 2日 13:20 usb-HFD_HS_USB_Dongle-if02-hidraw -> ../../hidraw2
# lrwxrwxrwx 1 root root 13  9月 2日 13:20 usb-HFD_HS_USB_Dongle-if03-hidraw -> ../../hidraw3
# lrwxrwxrwx 1 root root 13  9月 2日 13:20 usb-HFD_HS_USB_Dongle-if04-hidraw -> ../../hidraw4
ls -l /dev/input/by-id/ | grep -i "hfd" # hfd替换成 `evtest` 中查找到的名称中的一部分即可


```
