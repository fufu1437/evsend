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
