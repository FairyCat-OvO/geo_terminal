# 地质勘探终端 geo_terminal 正式版（2026-12-29）

## 工程模块
- `main.c`：启动流程主线程，串口命令行交互。
- `rfid.c`：队员卡 RFID 读取线程。
- `auth.c`：准入授权码校验与 0x0066 准入上报。
- `servo.c`：仪器舱门 / 岩芯箱锁舵机控制与手动菜单。
- `alarm.c`：疲劳驾驶 / 野外超时蜂鸣报警与自测菜单。
- `msg_handle.c`：平台下行报文（0x8816 准入应答、0x8818 报警下发）解析。
- `gps_handle.c`：GPS 采集、定位解析、周期上报线程。
- `gps_report.c`：0x0200 定位帧组帧（报警位 / 状态位 / 经纬度 / 时间 / 里程）。
- `net.c`：TCP 连接、组包转义、校验与收发。
- `track.c`：`uppath` 历史离线轨迹上传。
- `led.c/.h`：运行状态指示灯线程，按启动 / 正常 / 报警 / 无网或未定位四种状态跑红/绿/蓝灯效。
- `photo.c/.h`：光电门采集线程，读 `/dev/light_E`，遮挡=解锁(开)、无遮挡=落锁(关)，只更新箱锁状态并上报，不驱动舵机；拿开光电解锁落锁时同时解除全部报警（蜂鸣停、疲劳/超时位清零）；节点未就绪时周期重试，不退出线程。
- `geotrack_*.txt`：离线轨迹数据，`uppath 文件名` 指定上传哪一份：
  - `geotrack_shijiazhuang_beijing_tianjin_shanghai.txt`：石—京—津—沪 4 点（默认）。
  - `geotrack_shijiazhuang_beijing_tianjin.txt`：石—京—津 3 点（孤立点）。
  - `geotrack_sjz_beijing_tianjin.txt`：石—京—津 21 点连续插值轨迹。
  - `geotrack_museum_to_cug.txt`：博物馆→地大 62 点实测连续轨迹。

## 编译（Ubuntu 虚拟机，交叉编译）
```bash
make clean && make
file geo_terminal                 # 确认 ARM EABI5、静态链接
sudo cp geo_terminal /source/rootfs/app/
sudo chmod +x /source/rootfs/app/geo_terminal
```
交叉编译器：`arm-none-linux-gnueabi-gcc`（见 Makefile）。

## 状态指示灯（LED）灯效
- **启动状态**：绿灯亮 200ms，灭 300ms，循环（启动后最多 10 秒）。
- **正常运行**：绿灯亮 200ms，灭 1s，循环。
- **报警（疲劳/超时，且网络通、已定位）**：红100灭50 → 红100灭50 → 绿100灭50 → 绿100灭50 → 蓝100灭50 → 蓝100灭350，循环。
- **报警 / 无网络 / GPS 采不到**：红300灭200 → 绿300灭200 → 蓝300灭200，循环。

> 三色灯由 `fs6818_led.ko` 驱动，字符设备 `/dev/led`，ioctl 控制：
> `LED_ON=0x40044c00`、`LED_OFF=0x40044c01`（厂家二进制常量，硬编码不依赖头文件宏），
> 入参颜色字符 `'r'=红 'g'=绿 'b'=蓝`。上板必须先 `insmod fs6818_led.ko`，
> 否则 `/dev/led` 不存在、灯不亮（程序不崩，打开失败会打日志并跳过）。

## 灯效排查对照（v23.7）
- 主程序启动串口出现 `[LED] v23.7 ... opened` 才表示跑的是最新 ioctl 版；没有版本号说明板子仍是旧二进制，需重新 `make clean && make` 并替换。
- 启动会先跑三色自检：`self-check ON RED/GREEN/BLUE`，板上依次红→绿→蓝各亮一下。
- 任何 ioctl 失败会打 `[LED] ioctl FAIL cmd=... color=... errno=...`；状态行会打 `[LED] mode=... net= gps= alarm=`。
- 独立对照程序 `tools/led_factory_test.c`（厂家逻辑还原）：在虚拟机交叉编译成独立程序上板，若它能正常红/绿/蓝闪而主程序不能，问题在主程序集成层；若它也不闪，是板子驱动/节点没就绪。

## 上板步骤（开发板串口）
1. 4G 拨号联网，确认 `usb0` 拿到 IP、默认路由可用。
2. 核对板子系统时间（帧时间取本机 RTC，过期时间平台不落状态）：
   ```bash
   date
   date -s "2026-12-29 16:50:00"    # 时间不准先手动设当前时间
   ```
3. 加载内核模块（含三色灯驱动 fs6818_led.ko、光电门驱动 light_electric_driver.ko）：
   - 光电门拨码前置：SW8 拨到 A8/A9，D14 拨到 ON。
   ```bash
   insmod servo.ko
   insmod fs6818_pwm.ko
   insmod rfid_driver.ko
   insmod fs6818_led.ko
   insmod light_electric_driver.ko
   ```
   光电门是 misc 设备，加载后自动建 `/dev/light_E`，无需 mknod。
   二分对照：`tools/light_electric_test` 为厂家测试程序，先在板子上跑它，挡/拿能来回打印 `shade`/`no shade` 才说明驱动、拨码、硬件、GPIO 正常；若 test 也不变，问题在驱动/拨码/硬件，与主程序无关。
   灯驱动只注册字符设备号、不自动建 `/dev` 节点，需手动 mknod：
   ```bash
   cat /proc/devices | grep -i newled     # 核对主设备号（一般为 500）
   mknod /dev/led c 500 0                  # 主/次设备号以 /proc/devices 实际为准
   ls /dev/led
   ```
   本包 `ko/` 目录附了 `fs6818_led.ko`；若当前目录没有，用全路径 `insmod /路径/ko/fs6818_led.ko`。
4. 起程序：
   ```bash
   ./geo_terminal
   ```

## 串口命令
- `alarm`：报警自测菜单（蜂鸣器联动 + 报警上报）。
- `servo`：舵机管理菜单（开门 / 关门 / 解锁 / 落锁）。
- `uppath [文件名] [间隔ms]`：上传历史离线轨迹，间隔缺省 1500ms。
- 刷队员卡后直接输入 3 位授权码回车上报准入。
- `Ctrl+C` 退出。

## 0x0200 状态位（后端实测口径）
- bit1 已定位
- bit2 疲劳驾驶 / 野外超时报警
- bit22 样品箱门（仅 DOOR 告警落单，不进弹窗字段）
- bit23 风扇
- bit25 准入通过 accessPass
- bit26 仪器舱门 cabinDoorState
- bit27 岩芯箱锁 coreLockState（光电门遮挡=开 1，无遮挡=关 0）

## 时间字段说明
组帧日期取板子当前 RTC 日期；时分秒优先用 GPS UTC 时间（+8 转北京），
未定位时用 RTC 时间兜底。不要把日期写死成固定值，否则平台判过期帧、状态字段不刷新。


---

by 第九小组成员! cxy wjj sx ljy zmy lyx
