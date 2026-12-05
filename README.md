# OSZSO Vibe Coding Gateway
<p align="center">
  <img src="assets/oszso.png" alt="OSZSO" width="180">
</p>

<p align="center"><strong>Bluetooth Remote · USB HID · USB Microphone · Vibe Coding</strong></p>

> 将蓝牙遥控器变成 AI 编程助手的实体语音键与快捷键控制器。

OSZSO Vibe Coding Gateway 是一个运行在 ESP32-S3 上的 BLE 遥控器网关。它通过蓝牙连接遥控器，再通过 USB OTG 向电脑提供标准 USB HID 键盘、媒体控制器和 UAC1 麦克风。所有配对、按键映射、快捷键和状态查看功能都通过网页完成，不需要安装 Windows、macOS 或 Linux 客户端。

当前已用 Xiaomi Bluetooth Remote 2 Pro（RC003）完成实机验证，项目结构按可扩展的 BLE HID 遥控器适配器设计，后续可以增加更多型号。
## 网页界面预览

<p align="center">
  <img src="assets/web-ui-preview.png" alt="OSZSO Vibe Coding Gateway 遥控器与状态页面" width="100%">
</p>

<p align="center">
  <img src="assets/web-ui-preview-details.png" alt="OSZSO Vibe Coding Gateway 按键映射、测试与日志页面" width="100%">
</p>

## 项目亮点

- **网页配置**：扫描、配对、重连、查看电量和连接状态
- **USB 外设输出**：键盘、媒体控制器和 USB 麦克风同时工作
- **Vibe Coding 快捷键**：支持 Ctrl、Shift、Alt、Win 及自定义主键组合
- **完整按键逻辑**：短按、长按、连续触发和多键组合
- **配置文件**：可为不同软件或工作流保存最多 4 组独立按键映射，并在网页中快速切换
- **语音输入链路**：遥控器语音键 → BLE ATVV → ESP32-S3 → USB UAC1 麦克风
- **可视化界面**：实物遥控器图片、按键高亮、日志开关和音频状态
- **无客户端**：手机、平板、Windows、macOS 和 Linux 浏览器均可配置

## 工作方式

```text
BLE 蓝牙遥控器
        │
        ▼
 ESP32-S3 网关
   ┌────┼────┐
   ▼    ▼    ▼
USB HID  UAC1  Web UI
键盘/媒体  麦克风  配置/日志/状态
```

## 已验证硬件

- ESP32-S3-N16R8 双 USB 开发板
- Xiaomi Bluetooth Remote 2 Pro / RC003
- 开发板串口 USB：刷写固件和查看日志
- 开发板原生 USB OTG：连接被控电脑

ESP32-S3 原生 USB 使用 GPIO19（D-）和 GPIO20（D+），不要将这两个 GPIO 分配给其他外设。

## 快速开始

### 1. 编译

安装 PlatformIO 后，在项目目录执行：

```powershell
platformio run
```

已验证环境：PlatformIO `espressif32@6.10.0`、Arduino-ESP32 2.x、ESP32-S3-N16R8。

### 2. 刷写

```powershell
platformio run -t upload --upload-port COMx
platformio device monitor -p COMx -b 115200
```

使用开发板上带串口的 USB 接口刷写；原生 USB OTG 接口连接需要使用遥控器控制的电脑。

### 3. 打开网页

首次启动时，ESP32 会创建配置热点：

| 项目 | 默认值 |
|---|---|
| Wi-Fi 名称 | `OSZSO-VibeCoding` |
| Wi-Fi 密码 | `123456789` |
| 配置地址 | `http://192.168.4.1` |

连接热点后打开配置地址，点击“扫描设备”，选择蓝牙遥控器并完成配对。连接成功后，可以在遥控器图片或右侧按键映射区域配置动作。

网页中的“配置文件”可以保存不同工作流的快捷键，例如“Vibe Coding”“媒体控制”和“演示文稿”。切换配置文件会立即切换当前遥控器按键映射，不需要重新配对。

默认密码仅用于首次配置；在公开或复杂网络环境中使用时，请注意配置热点的安全性。

## 当前验证状态

- ESP32-S3-N16R8：编译、刷写和串口启动验证通过
- BLE HID：连接、报告订阅和按键映射验证通过
- ATVV 语音链路：初始化和语音按键验证通过
- USB UAC1：Windows 已识别为麦克风
- Wi-Fi：配置热点和路由器连接均已验证
- 标准电池服务：已验证电量显示
- 更多遥控器型号和长时间多设备稳定性：持续开发中

## 项目结构

```text
src/                    ESP32-S3 固件和嵌入式网页
assets/oszso.png        OSZSO Logo
assets/remote-user.png  遥控器实物图
assets/web-ui-preview.png 网页遥控器与状态截图
assets/web-ui-preview-details.png 网页功能区截图
assets/appreciation.png 项目赞赏码（仅用于 GitHub 页面）
platformio.ini          PlatformIO 构建配置
NOTICE.md               第三方来源和授权说明
LICENSE-OSZSO.md        OSZSO 自有代码授权条款
LICENSE-GPL-3.0.txt     GPL 来源代码的原许可证
```

## 支持与感谢

如果这个项目对你有帮助，欢迎自愿支持项目的持续开发、兼容性测试和硬件调试。感谢每一位体验、反馈和支持 OSZSO Vibe Coding Gateway 的朋友。

<p align="center">
  <img src="assets/appreciation.png" alt="OSZSO 项目赞赏码" width="360">
</p>
## 版权与授权

本仓库采用**混合授权**，不是一个可以整体按 MIT、Apache 或 GPL 使用的项目：

1. OSZSO 自主编写的固件、网页界面和项目文档，适用 [`LICENSE-OSZSO.md`](LICENSE-OSZSO.md)。未经书面许可，不授予商业销售、商业集成、再发布或创建衍生项目的权利。
2. `src/button_decoder.cpp` 中来自 GPL 项目的映射和相关部分，继续适用 [`LICENSE-GPL-3.0.txt`](LICENSE-GPL-3.0.txt)，具体来源见 [`NOTICE.md`](NOTICE.md)。GPL 部分不能被本项目的自定义限制性条款收回。
3. Arduino、ArduinoJson、BLE、USB 等第三方组件继续遵守各自原始许可证。
4. `assets/oszso.png` 为 OSZSO 品牌 Logo，未经许可不得用于暗示官方授权或商业产品。

如果你希望将本项目整体改为统一的非商业许可证，需要先独立重写 GPL 来源部分，或取得相关版权所有者的授权。

## 免责声明

本项目是独立的开源硬件/软件实验项目，不是 Xiaomi、OpenAI、ChatGPT 或 Codex 的官方产品。Xiaomi、ChatGPT 和 Codex 是其各自所有者的商标。固件按“现状”提供，不承诺适用于所有遥控器、电脑或操作系统。

## GitHub 搜索关键词

`ESP32-S3` · `Bluetooth Remote` · `BLE HID` · `USB HID` · `USB microphone` · `UAC1` · `ChatGPT` · `Codex` · `Vibe Coding` · `PlatformIO` · `web configuration`

## 参与开发

欢迎提交问题反馈和兼容性测试结果。提交代码前，请确认你拥有所提交内容的版权，并接受本项目的混合授权结构。
