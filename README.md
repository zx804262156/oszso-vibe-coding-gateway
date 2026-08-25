# OSZSO Vibe Coding Gateway

将蓝牙遥控器接入 ESP32-S3，转换为电脑可识别的 USB HID 键盘/媒体控制器和 USB UAC1 麦克风，面向 ChatGPT、Codex 等 AI 工具的语音输入与快捷键控制。配置界面直接运行在 ESP32 上，不需要安装 Windows、macOS 或 Linux 客户端。

项目名称采用通用的“Vibe Coding Gateway”，当前以小米蓝牙遥控器 2 Pro（RC003）作为已验证示例，后续可继续增加其他 BLE HID 遥控器的适配器。

建议 GitHub 仓库名：`oszso-vibe-coding-gateway`。建议仓库 Topics：`esp32-s3`、`bluetooth-remote`、`ble-hid`、`usb-hid`、`usb-microphone`、`chatgpt`、`codex`、`vibe-coding`。

## GitHub 搜索关键词

`ESP32-S3` · `Bluetooth Remote` · `BLE HID` · `USB HID` · `USB microphone` · `UAC1` · `ChatGPT` · `Codex` · `Vibe Coding` · `web configuration` · `Xiaomi RC003`

## 当前功能

- 网页扫描、选择和保存蓝牙遥控器，自动重连
- BLE HID 键盘、Consumer Control 和标准电池服务
- USB OTG 输出标准 USB 键盘、媒体控制器和 UAC1 麦克风
- 遥控器按键短按、长按、连续触发和自定义多键组合
- 网页键盘可视化配置，支持左/右 Windows 键及小键盘
- 网页显示 BLE、HID、语音通道、电量和音频链路状态
- ESP32 同时提供配置热点和路由器 Wi-Fi 连接
- 网页日志开关、遥控器按键高亮和实物图片映射

## 硬件

- ESP32-S3-N16R8 双 USB 开发板
- 一个支持的 BLE HID 蓝牙遥控器（当前已验证 Xiaomi Bluetooth Remote 2 Pro / RC003）
- 串口 USB 线，用于刷机和日志
- 原生 USB OTG 口连接电脑，用于模拟外设

ESP32-S3 原生 USB 使用 GPIO19（D-）和 GPIO20（D+），不要将这两个脚分配给其他外设。

## 编译与刷写

安装 PlatformIO 后，在项目根目录执行：

```powershell
platformio run
platformio run -t upload --upload-port COMx
platformio device monitor -p COMx -b 115200
```

已验证环境：PlatformIO `espressif32@6.10.0`、Arduino-ESP32 2.0.17。双 USB 开发板刷写时使用带串口的接口；原生 USB OTG 接口连接被控电脑。

## 第一次使用

1. 手机或电脑连接配置热点：`OSZSO-VibeCoding`。
2. 默认密码：`123456789`。
3. 浏览器打开 `http://192.168.4.1`。
4. 点击“扫描设备”，选择遥控器并完成配对。
5. 连接成功后，在网页遥控器或右侧按键映射区域配置动作。

网页蓝牙扫描由 ESP32 执行，并不是 Web Bluetooth，因此普通浏览器即可使用配置页面。

## 当前验证状态

- ESP32-S3-N16R8 已完成编译、刷写和串口验证（COM4）。
- BLE HID、ATVV 语音通道、USB UAC1 麦克风、Wi-Fi 和标准电量服务已联调。
- 已验证目标遥控器连接、电量显示和网页按键映射。
- 更多遥控器型号及长时间多设备稳定性仍需继续验证。

## 免责声明

OSZSO Vibe Coding Gateway 是开源社区项目，不是 Xiaomi、OpenAI、ChatGPT 或 Codex 的官方产品。Xiaomi、ChatGPT 和 Codex 是其各自所有者的商标。

## 许可证

GPL-3.0-or-later。第三方来源见 `NOTICE.md`。
