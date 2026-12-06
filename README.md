# OSZSO Vibe Coding Gateway

<p align="center"><img src="assets/oszso.png" alt="OSZSO" width="180"></p>
<p align="center"><strong>蓝牙语音遥控器 → USB 快捷键与麦克风 · 网页配置 · AI 状态灯</strong></p>

用一只蓝牙语音遥控器，为电脑提供实体快捷键和按住说话的语音输入。ESP32-S3 通过蓝牙连接遥控器，通过原生 USB OTG 输出键盘、媒体控制和麦克风；手机或电脑浏览器负责配置。

项目面向 ChatGPT、Codex 等 Vibe Coding 场景。基本按键和音频无需专用电脑桥接程序；可选的 AI 状态灯通过 Wi-Fi MCP 与支持生命周期钩子的本地客户端连接。

> **阶段快照：`v0.5.0-snapshot.1`，2026-12-06。** 本快照收录基于 `e23a1d9`、最后经用户确认可用的语音修正、网页、状态灯与 MCP 功能，并加入发布前脱敏和交接文档。以该标签对应的提交固定版本，旧标签 `v0.3-working` 不代表本快照。完整版本边界与实测证据见 [交接文档](docs/HANDOFF.md)。

## 当前支持范围

| 项目 | 当前范围 | 验证情况 |
|---|---|---|
| 开发板 | ESP32-S3-N16R8，16 MB Flash / 8 MB PSRAM，双 USB 接口 | 用户实机使用 |
| 遥控器 | 小米蓝牙遥控器 2 Pro / RC003，适配器 `xiaomi-rc003` | 按键、语音及电量功能已使用；并非所有小米遥控器通用 |
| USB 主机 | 标准 USB HID 与 UAC1 麦克风 | Windows 实测；macOS / Linux 待验证 |
| 网页 | 浏览器访问开发板，支持窄屏布局 | Edge 自动化覆盖 320–1536 px；不代表所有手机浏览器均实测 |
| ChatGPT 语音 | Windows 客户端，用户使用 `Ctrl + Shift + D` | 按住说话实测可用；快捷键依客户端配置和版本而定 |
| AI 状态灯 | 支持本地 MCP 工具钩子的 Codex / 本地 Work 执行路径 | 本机自动联动已测；普通 ChatGPT 聊天、云端任务待验证 |
| 板载 RGB | WS2812，当前板使用 GPIO48 | GPIO48 实测；网页可选 GPIO38，但本板未验证该引脚 |

更多品牌遥控器是后续方向。当前没有通用 BLE HID 自动适配，Apple、Chromecast 等型号尚未实现。

## 已实现功能

- **网页控制台**：按键映射、配置方案、连接状态、日志、设置与关于；真实遥控器照片与按键高亮。
- **蓝牙管理**：扫描、选择、保存目标、重连、重置配对，显示连接状态和电量；未上报电量时显示未知。
- **快捷键**：普通按键短按、长按、可选连续触发；可视化键盘、自定义多键组合、左右修饰键及仅修饰键组合。最多保存 4 个方案。当前取消双击功能。
- **独立语音键**：按住开启遥控器音频，并保持所配快捷键；松开停止音频并释放快捷键。语音键不参与普通长按/连发逻辑。
- **USB 麦克风**：BLE ATVV 音频经 ADPCM 解码，输出 UAC1、16 kHz、16 bit、单声道音频；提供收包、丢包、队列和 USB 短写计数。
- **网络配置**：配置热点与路由器连接，保存 Wi-Fi，自动重连，BOOT 长按清除路由器配置。
- **本地灯效**：语音和其他按键分别设置颜色、亮度，支持单独测试。
- **AI 状态灯**：工作、等待批准、本轮完成、用户停止；分别设置颜色、亮度、呼吸/闪烁/常亮/熄灭，以及闪烁次数和时间，支持保存和预览。

## 网页展示

以下图片由当前网页源码配合模拟 API 数据生成，用于展示布局，**不作为真实设备在线、电量或引脚状态的证据**。

![桌面按键映射](assets/web-console-desktop.png)

<details>
<summary>设置页面与手机布局</summary>

![灯效与设置](assets/web-console-settings.png)

<img src="assets/web-console-mobile.png" alt="手机布局" width="390">

</details>

## 从零配置与运行

### 1. 准备与编译

准备上述开发板、RC003 遥控器，以及能传输数据的 USB 线。

- **串口 / UART USB 口**：烧录和日志。本机最近使用 COM5，换电脑后必须重新确认。
- **原生 USB OTG 口**：连接被控电脑，提供 HID 与麦克风。仅连接串口口不能替代 OTG 外设连接。
- GPIO19 / GPIO20 分别用于原生 USB D− / D+，不要分配给其他外设。

安装 PlatformIO Core，确认命令行可以执行 `platformio`。克隆后切换到阶段标签，以免后续分支更新改变复现目标。

```powershell
git clone https://github.com/zx804262156/oszso-vibe-coding-gateway.git
Set-Location oszso-vibe-coding-gateway
git switch --detach v0.5.0-snapshot.1
platformio device list
platformio run -e esp32-s3-n16r8
```

实际构建入口是 [platformio.ini](platformio.ini)，环境为 `esp32-s3-n16r8`，板定义为 `esp32-s3-devkitc-1`，使用 `qio_opi` 和 `default_16MB.csv`。

**构建环境边界：** 最近成功编译、烧录使用本机缓存的 pioarduino 平台 `55.03.311`、Arduino-ESP32 `3.3.11`、ArduinoJson `7.4.3`、PlatformIO Core `6.2.0.post1`。仓库的 platform URL 没固定提交，ArduinoJson 使用 `^7.0.0`；新安装可能解析到其他版本。干净机器完整复现尚未验证。旧 README 的 Arduino 2.x 环境说明不适用于当前音频实现。历史本机构建方式见 [HANDOFF](docs/HANDOFF.md)，本次没有改动依赖配置。

### 2. 烧录并查看启动日志

COM5 只是最近实测端口，执行前按 `platformio device list` 结果替换。

```powershell
platformio run -e esp32-s3-n16r8 -t upload --upload-port COM5
platformio device monitor -p COM5 -b 115200
```

应看到配置热点和 USB / 音频初始化日志。先关闭串口监视器再重新烧录，避免端口占用。启动横幅目前仍显示 `v0.4`，不能凭此判断是否包含本快照全部功能。

### 3. 配置网络与蓝牙

开发板启动后提供以下**公开出厂默认值**：

| 项目 | 默认值 |
|---|---|
| 配置热点 | `OSZSO-VibeCoding` |
| 热点密码 | `123456789` |
| 配置页面 | `http://192.168.4.1` |

1. 连接热点，浏览器打开配置页面。
2. 在“连接状态”配置路由器 Wi-Fi，保存后查看获得的地址。需要 MCP 联动的电脑必须能通过局域网访问该地址。
3. 按住遥控器返回＋主页约 3 秒进入配对状态，待灯闪烁；在网页扫描并选择对应遥控器，必要时按一下遥控器唤醒。
4. 若安全配对失败，使用网页“重置蓝牙配对”，再让遥控器重新进入配对状态。
5. 等待蓝牙连接成功；语音通道应显示 ATVV 就绪。电量可能稍后更新。

路由器地址由 DHCP 分配，可能改变；可在路由器设置地址保留，并同步更新 MCP URL。当前没有 mDNS 域名。

**重置 Wi-Fi：** 正常运行时长按开发板 BOOT（部分板标 BOT）约 5 秒，清除已保存的路由器 Wi-Fi，再连接配置热点。RST 只重启；不要把按住 BOOT 再按 RST 的下载模式操作当成 Wi-Fi 重置。此重置不清空按键方案和灯效配置。

### 4. 验证按键与麦克风

1. OTG 口连接 Windows，确认 HID 已连接，系统出现 USB 麦克风。
2. 在文本编辑器中测试方向、回车等普通按键。“设置与关于”的 USB 快捷键测试可选择自定义组合，会实际向 OTG 主机发按键。可用手机网页发起测试，让电脑上的目标窗口保持焦点。
3. 在“按键映射”点击遥控器按钮或卡片编辑动作。语音键选择自定义组合，例如本机已验证的 `Ctrl + Shift + D`；它使用按住/释放语义，不设置普通长按动作。
4. 在 Windows 声音设置或录音应用中选择开发板麦克风，**持续按住语音键**说话，松开结束。重复数次，确认每次都能重新开始。
5. 在 ChatGPT Windows 客户端确认语音快捷键和输入设备。让客户端获得焦点，按住遥控器语音键说话、松开结束。是否发送消息由客户端决定，固件没有自动发送文字的步骤。
6. 回归检查：连续说话至少 10 秒；先说 1 秒、保持按住并静默几秒、再说话。检查第二段仍有音频，且无快捷键卡住。

网页“麦克风就绪”仅说明固件初始化，不能代替电脑录音验证。早期曾有断音和识别不准反馈；当前没有标准录音、误码率或识别率测试报告。

### 5. 可选：配置 AI 状态灯

本地按键灯不依赖 MCP。自动 AI 状态灯需要支持本地 MCP 工具钩子的客户端；安装说明和 7 个钩子模板位于 [integrations/codex](integrations/codex/README.md)。

1. 在网页启用板载灯，本板选择 GPIO48；先分别测试语音灯、其他按键灯和 GPT 灯效。
2. MCP 地址为 `http://<开发板局域网地址>/mcp`，服务名使用 `oszso_gateway`。`mcp-config.toml` 中的 `192.0.2.1` 是文档专用示例地址，必须替换为自己的设备地址；合并已有配置，不覆盖整个用户配置文件。
3. 将 `integrations/codex/hooks.json` 的钩子合并到客户端钩子文件，保留原有内容；在客户端审查并信任钩子。
4. 刷新连接或重启客户端，开始新一轮本地对话，观察网页事件计数和工作灯。随后验证真实等待批准、完成和停止事件；网页预览不等于自动联动成功。

灯只表示生命周期事件，不会批准操作或代替用户决策。思考与输出目前合并为“工作中”。语音灯优先于普通按键灯，之后才是 GPT 灯；状态超过 15 分钟没有新事件会过期，熄灭不等于任务完成。

网页与 MCP 使用局域网 HTTP，没有认证和 TLS，不应直接暴露到公网。出厂热点密码也不是个人秘密，请在受信任网络使用。

## 排查入口

| 现象 | 先检查 |
|---|---|
| 网页高亮，电脑没反应 | OTG 数据线、`usbMounted`、目标窗口焦点、映射内容 |
| 电脑有麦克风，但无声 | ATVV 就绪、按住语音键、系统输入设备、`audioPackets` 是否增长 |
| 静默后再说没有音频 | 保存日志，查 ATVV 开始/结束及丢包；不要把空 HID 报告重新当成松手 |
| 用一段时间网页打不开 | 查当前 DHCP 地址，尝试配置热点，保存串口和 Wi-Fi 日志；长期稳定性待验证 |
| MCP 已连接但灯不自动变化 | 钩子是否识别/信任、是否为本地支持路径、是否已开新回合、事件数是否增长 |

接口包括 `/api/status`、`/api/audio`、`/api/logs`、`/api/wifi`、`/api/led`、`/api/gpt` 和 `/api/capabilities`。响应和日志可能包含设备地址，公开前先脱敏。

## 开发与交接

- [阶段交接、验证记录和上传清单](docs/HANDOFF.md)
- [旧方案与避坑记录](docs/DECISIONS.md)
- [MCP 与钩子接入](integrations/codex/README.md)
- `scripts/check_web.cjs`：网页模拟测试；`check_mcp_device.py`、`check_led_patterns.py`：真实设备测试；`check_codex_bridge.cjs`：客户端发现检查。它们不是运行依赖，执行前看交接文档中的前提和副作用。

## 支持与感谢

感谢提供硬件测试、问题反馈和使用建议的朋友。如果项目对你有帮助，也欢迎支持后续开发和兼容性测试。

<p align="center"><img src="assets/appreciation.png" alt="OSZSO 项目赞赏码" width="320"></p>

## 版权与授权

现有仓库包含 [OSZSO 自定义非商业条款](LICENSE-OSZSO.md)、[GPL-3.0 许可证](LICENSE-GPL-3.0.txt) 和 [第三方来源说明](NOTICE.md)。`src/button_decoder.cpp` 标注 RC003 映射来自 GPL 项目；第三方内容仍按原许可处理。OSZSO 条款自称 source-available，并非 OSI 认可的开源许可证。

**整体发布和分发的许可相容性尚未完成核对。** 保留这些文件不等于已解决 GPL 来源代码与自定义限制的关系；发布前需确认适用范围，以及照片、Logo 等资源的分发权。本次归档现状，没有改写许可证，也没有给出整体许可合规结论。

项目为独立实验项目，与 Xiaomi、OpenAI、ChatGPT、Codex 无官方关联，不保证所有遥控器、主机或客户端版本兼容。

搜索关键词：`ESP32-S3` · `Xiaomi RC003` · `Bluetooth Remote` · `USB HID` · `USB Microphone` · `UAC1` · `ChatGPT` · `Codex` · `MCP` · `Vibe Coding` · `WS2812`。
