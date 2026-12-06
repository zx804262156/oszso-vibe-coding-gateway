# 阶段交接：小米蓝牙语音遥控器 / OSZSO Vibe Coding Gateway

整理日期：2026-12-06，Asia/Hong_Kong。面向下一位维护者或 AI。

## 1. 快照边界与版本差异

最后认可版本来自**归档时的未提交工作区**，不是当时最新提交。用户在 GPT 灯效加入呼吸、闪烁、常亮、熄灭、次数和时间设置后回复“可以使用”，这是本次锁定点。首次归档只整理文档；随后用户明确授权“按你说的上传github”，本阶段加入示例脱敏、忽略规则和展示截图，运行源码、依赖、开发板均未改动。

发布标识为 `v0.5.0-snapshot.1`；以包含本文件和完整快照的提交为准。可用 `git rev-list -n 1 v0.5.0-snapshot.1` 获取实际提交 SHA，避免在提交内部填写无法自引用的 SHA。以下 Git 状态表与未提交清单保留的是**归档前基线**。

| 项目 | 核对结果 |
|---|---|
| 实际目录 | `D:\AI\GPT\小米蓝牙遥控器` |
| 分支 | `main`，跟踪 `origin/main` |
| 归档前 HEAD | `e23a1d984e0a6d3d1e4ebc888cc85a1b330031bd`，`Redesign key mapping workspace` |
| Git 状态 | 初始为 `main...origin/main`，无 ahead/behind 数；本轮没有 fetch，远端最新状态未重新查询 |
| 旧标签 | `v0.3-working`，解析到 `a0e3cdcbf52d4d58d2e4424309625f7ffa28506f`，不代表当前版 |
| 阶段标签 | `v0.5.0-snapshot.1`，用户已授权创建并推送 |
| 代码版本 | 启动和 capabilities 仍为 `0.4`；MCP serverInfo 为 `0.5.0`，未统一 |
| 最后构建产物 | `.pio/build/esp32-s3-n16r8/firmware.bin`，1,678,592 字节，文件时间 2026-12-06 22:04:20 |
| 产物 SHA-256 | `aa392a5c966b62614146d83a1a6fce343cc0b6adf85c943078bce267d9f449ff` |

产物大小、时间与前阶段烧录记录吻合；没有从开发板回读 Flash 做逐字节校验，也未证明干净机器能生成相同二进制。

### 已修改但未提交

本轮开始前有 8 个跟踪文件修改，67 行新增、27 行删除，不含未跟踪文件：

| 文件 | 当前改动用途 |
|---|---|
| `src/main.cpp` | 状态灯/MCP 接入、按住语音与释放状态修正、新页面拼装、LED API |
| `src/mapping.cpp` | 迁移遗留语音长按快捷键，禁用语音普通长按/连发 |
| `src/usb_actions.cpp`、`src/usb_actions.h` | `pressUsbAction()` 返回实际是否按下，避免空动作被标为保持中 |
| `src/web_ui.h`、`src/web_ui_extra.h` | 语音编辑逻辑和页面配合修改 |
| `src/wifi_manager.cpp`、`src/wifi_manager.h` | 自动重连、非阻塞重试 |

### 未跟踪但属于当前可用版

遗漏以下新增源码会缺功能或无法编译；配套工具、配置与展示也应随快照审阅：

```text
src/button_led.cpp
src/button_led.h
src/gpt_bridge.cpp
src/gpt_bridge.h
src/gpt_pattern.h
src/web_console.h
src/web_theme_dark.h
integrations/codex/README.md
integrations/codex/hooks.json
integrations/codex/mcp-config.toml
scripts/check_codex_bridge.cjs
scripts/check_led_patterns.py
scripts/check_mcp_device.py
scripts/check_web.cjs
assets/web-console-desktop.png
assets/web-console-mobile.png
assets/web-console-settings.png
assets/web-console-tablet.png
```

归档另有 `README.md` 更新和 `docs/HANDOFF.md`、`docs/DECISIONS.md` 新建；上传准备还更新 `.gitignore`、集成配置与开发脚本，并重新生成模拟截图。这些不改变运行固件。

### 源码指纹

覆盖 `src/` 全部文件和 `platformio.ini`，共 31 个文件。每行采用正斜杠相对路径、一个空格、小写 SHA-256；按路径序号（Ordinal）排序后以 LF 拼接、末尾有 LF，按无 BOM UTF-8 再计算整体 SHA-256：

```text
4f5b1dc7cf30db455e051e46413847d48fceedd38aa3efeb62c40b031f738d36
```

在根目录使用以下只读命令复核。此指纹不覆盖文档、模板和截图，不能代替未来包含全部文件的 Git 提交。

上面的值是当时本机构建工作区的原始字节指纹，会受 CRLF/LF 转换影响。跨平台检出后应优先核对下面的 **Git 规范内容指纹**，不要仅因换行差异判定固件逻辑改变。

```powershell
$files = @(Get-ChildItem src -File -Recurse) + @(Get-Item platformio.ini)
$lines = @($files | ForEach-Object {
  $relative = $_.FullName.Substring((Get-Location).Path.Length + 1).Replace('\','/')
  $hash = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLower()
  "$relative $hash"
})
[Array]::Sort($lines, [StringComparer]::Ordinal)
$bytes = [Text.Encoding]::UTF8.GetBytes([string]::Join("`n", $lines) + "`n")
$sha = [Security.Cryptography.SHA256]::Create()
([BitConverter]::ToString($sha.ComputeHash($bytes))).Replace('-','').ToLower()
```

阶段提交中相同 31 个文件的 Git blob 内容指纹（算法同上，文件内容直接取 Git 对象，不受检出换行影响）：

```text
0ed72fd41dd5d24a9675c5050d9736bc8996ad64fbda62c985515360827a0c1e
```

下载标签后可用标准库脚本验证：

```python
import hashlib, subprocess
ref = "v0.5.0-snapshot.1"
names = subprocess.check_output([
    "git", "ls-tree", "-r", "--name-only", ref, "--", "src", "platformio.ini"
], text=True).splitlines()
lines = [name + " " + hashlib.sha256(subprocess.check_output([
    "git", "show", ref + ":" + name
])).hexdigest() for name in names]
print(hashlib.sha256(("\n".join(sorted(lines)) + "\n").encode()).hexdigest())
```

## 2. 证据口径与实测记录

以下来自本段对话的用户反馈或前阶段工具记录。首次归档仅做只读核对；上传准备重新运行网页模拟回归与脚本静态/参数检查，**没有重新烧录、运行真实设备测试或复测声音**。原始录音、完整串口日志和全部执行输出未作为发布附件归档；对话引文与脚本入口不能冒充独立实验报告。

| 编号 | 记录 | 结论边界 |
|---|---|---|
| E01 | 用户“无法连续说10秒，似乎在5秒后就没声音了”，以及先说 1 秒、静默、再说无声 | 确认旧版现象；完整触发时序待核实 |
| E02 | 后续“现在看似乎是可以了” | 整体改善；不证明音质、丢包率或精确 10 秒测试通过 |
| E03 | 用户明确 Windows ChatGPT 与 `Ctrl + Shift + D`；长按修正后“可以使用了。下一个功能…” | 按住语音和快捷键方案获实机认可 |
| E04 | 按键灯后“测试没问题，要加入单独的亮度和颜色设置” | 本板 GPIO48 灯和按键反馈已测；GPIO38 未测 |
| E05 | 独立设置后“好了，下一步要研究一下gpt怎么与这个灯连接状态” | 设置方向认可；前阶段程序也检查独立亮度、0 亮度和保存 |
| E06 | 自动状态灯后“没问题 但状态要改成能自己定义的…” | 自动联动整体认可；真实本地会话观察到 working、approval，客户端识别 2 个工具和 7 个已信任钩子 |
| E07 | 自定义灯效刷入后最后回复“可以使用” | 最终认可点；不是所有平台和事件逐项实测结论 |
| T01 | 前阶段 `scripts/check_web.cjs` 通过 | 模拟 API + Edge，15 个视口及编辑器/方案/日志/灯效表单；不验证真实 BLE/音频 |
| T02 | 前阶段 `scripts/check_mcp_device.py` 通过 | 板端握手、工具、仲裁、过期、非法输入；状态为程序构造事件 |
| T03 | 前阶段 `scripts/check_codex_bridge.cjs` 通过 | 引擎发现两个工具、识别七个钩子，无配置错误；不单独证明真实审批/停止 |
| T04 | 前阶段 `scripts/check_led_patterns.py` 通过，含串口重启 | 有限/循环闪烁、常亮、熄灭、呼吸变化、非法时间、NVS 保存；是命令像素值，不是光学测量 |

T04 最初一次呼吸断言因 HTTP 采样未捕获足够高峰值失败，调整采样判据后通过，不能据此声称测得物理灯完整波形。真实手动 Interrupt 的单项观察记录不足；停止状态有板端事件验证，仍应补真实客户端回归。

上传准备时重新运行 T01：脱敏后的 15 个视口回归通过，4 张截图已更新；另检查 Python/JavaScript 与 TOML/JSON 语法、两个设备脚本缺少地址时安全退出、文档链接和待提交文本中的常见秘密/私人地址模式。未发现扫描模式命中，但这不构成全面审计结论。运行源码指纹与第 1 节一致，未重测硬件。

## 3. 当前入口与主循环

| 文件 | 职责 |
|---|---|
| [platformio.ini](../platformio.ini) | S3-N16R8 构建、Arduino、ArduinoJson |
| [src/main.cpp](../src/main.cpp) | 初始化、主循环、HTTP、普通键/语音会话、BOOT 重置 |
| [src/ble_remote.cpp](../src/ble_remote.cpp) | BLE 扫描/连接/配对、HID、ATVV 控制与音频、电池 |
| [src/hid_report_parser.cpp](../src/hid_report_parser.cpp)、[src/button_decoder.cpp](../src/button_decoder.cpp) | HID 解析和 RC003 映射；后者有 GPL 来源声明 |
| [src/mapping.cpp](../src/mapping.cpp)、[src/usb_actions.cpp](../src/usb_actions.cpp) | NVS 方案、语音迁移、HID/媒体、自定义组合按下与释放 |
| [src/uac_mic.cpp](../src/uac_mic.cpp)、[src/adpcm.cpp](../src/adpcm.cpp) | 音频队列、ADPCM 同步/解码、Arduino 3 USBAudioCard |
| [src/web_ui.h](../src/web_ui.h)、[src/web_ui_extra.h](../src/web_ui_extra.h) | 原页面与编辑器逻辑、扩展 |
| [src/web_theme_dark.h](../src/web_theme_dark.h)、[src/web_console.h](../src/web_console.h) | 当前深色样式、控制台组织、灯效表单 |
| [src/remote_user_asset.h](../src/remote_user_asset.h) | 照片内嵌 Base64，原图 `assets/remote-user.png` |
| [src/wifi_manager.cpp](../src/wifi_manager.cpp) | AP+STA、配置、重连 |
| [src/button_led.cpp](../src/button_led.cpp) | WS2812、本地设置、测试、优先级 |
| [src/gpt_bridge.cpp](../src/gpt_bridge.cpp)、[src/gpt_pattern.h](../src/gpt_pattern.h) | MCP、会话仲裁、灯效参数与时序 |
| [src/app_log.cpp](../src/app_log.cpp) | 运行日志 |
| [integrations/codex](../integrations/codex/README.md) | 接入说明、原生 MCP 工具钩子、配置片段 |

主循环顺序为 HTTP、Wi-Fi、BOOT、BLE、音频、语音/普通键、灯，末尾 `delay(2)`。网页由多个 PROGMEM 片段拼接，同步分块输出内嵌图片；没有单独前端构建步骤。不要只改旧页面就认为最终 UI 已同步替换。

### 按键链路

```text
RC003 BLE HID → HID usage page / report 解析 → decodeRemoteReport()
  → main.cpp 普通键状态机 → MappingStore 当前方案
  → runUsbAction() / USBHIDKeyboard / 媒体控制 → OTG 主机目标应用
```

普通键松开时发短按；600 ms 触发长按，启用重复时随后每 120 ms 重复长按动作。当前无双击。CUSTOM 支持左右修饰键和主键，允许主键 NONE 形成 Ctrl+Win 等组合。最多 4 个方案，保存在 NVS。网页高亮不代表主机收到 HID，必须核对 `usbMounted` 并实际测试应用。

### 语音和语音快捷键链路

```text
按住 RC003 语音键 → ATVV 开麦请求 / 开始确认
  ├→ 保持 VOICE.shortAction，默认 Ctrl+Shift+D
  └→ BLE ATVV ADPCM → FreeRTOS 队列 → ADPCM 解码
       → USBAudioCard → UAC1 麦克风 → 电脑应用
松开 / ATVV 结束 / BLE 断开 → 结束本轮并释放快捷键
```

- `0x04` 表示开始，之后才保持快捷键；`0x00` 是正常结束。空 HID 报告可能在仍按住时出现，不能据此关麦。
- `0x0A` 同步恢复 predictor / step index。输出为 16 kHz、16 bit、单声道。
- BLE 通知只入队，队列 12 帧，每帧最多 160 字节；主循环每轮最多取 4 帧。关注 dropped、usbShortWrites 和 queueDepth，不能只看 packets。
- `normalizeVoiceMapping()` 把遗留语音 CUSTOM 长按迁入 shortAction，清空 longAction/repeat；shortAction 是存储字段，不代表点一下可持续录音。
- `pressUsbAction()` 仅在确实按下时返回 true，空动作不能留下 held。结束时清状态，让下一次仍能重新触发。
- 遥控器硬件要求按住才传音频，未实现免按住录音或自动发送消息。
- `uacReady`、`voiceReady`、`usbMounted` 分别是音频初始化、ATVV 就绪、主机挂载，不能混用。

E03/E07 支持 Windows 真实使用；没有公开原始录音、标准采样对照或识别率报告。音频修改必须复测静默后续说、多轮开启和持续说话。

### 灯光与 GPT 状态链路

```text
本地客户端生命周期钩子 → 原生 mcp_tool：oszso_gateway.set_status
  → Wi-Fi HTTP POST /mcp → 会话仲裁 / 灯效参数
  → buttonLedLoop() → Arduino rgbLedWrite / WS2812
```

USB 负责 HID/UAC，Wi-Fi 负责状态，无需常驻 Python/curl/串口转发。`scripts/` 仅开发验证工具。

优先级：语音 > 普通键短闪 > 本地 LED 测试 > GPT（含预览）> 熄灭。反馈结束恢复仍有效 GPT 状态。BLE 回调只排队，GPIO/RMT 写在主循环，仅像素改变时更新。GPIO48 实测；GPIO38 只可选，不自动识别板型。

`/mcp` 为无状态 Streamable HTTP 子集：POST JSON-RPC，GET 405、无 SSE，DELETE 成功。工具只有 `set_status` 和 `get_status`，不接收聊天正文、音频或审批决定，不执行按键或批准操作。`/api/gpt` 读状态、`/api/gpt/config` 保存、`/api/gpt/preview` 临时预览，最长 30 秒。无认证/TLS，仅可信局域网。

| 事件 | 上报 | 用途 |
|---|---|---|
| UserPromptSubmit | working / start | 新回合取得归属 |
| PreModelRequest、PreToolUse、PostToolUse | working / resume | 同回合进展/审批后恢复 |
| PermissionRequest | approval / approval | 等待批准，不代表设备审批 |
| Stop | completed / complete | 本轮完成 |
| Interrupt | stopped / interrupt | 用户停止 |

只传状态、事件、source_id、turn_id。最多 8 个有效会话；approval 优先于 working，完成不盖过其他工作会话；忽略不匹配回合/子任务迟到事件。同状态更新只续有效期，不重置相位。15 分钟无新事件会过期；没有心跳，退出/休眠/断网不能立即判定。事件在 RAM，配置在 NVS `oszso-gpt`；本地灯设置在 `oszso-led`。

四灯效为 breathe/flash/steady/off。每组闪烁 1–30 次，亮/灭各 10–10000 ms，组间停顿 0–30000 ms；呼吸周期 200–30000 ms，完成/停止时长 0–600000 ms。完成/停止有限闪烁按完整组播放，其他情况仍受状态有效期限制。工作/批准不循环时闪完熄灭，但状态可仍保持。亮度 0–64，0 关闭该项。

本机全局配置在 `%USERPROFILE%\.codex\config.toml` 与 `hooks.json`，不在仓库。实测客户端包 `26.1123.13983.0`、引擎 `codex-cli 0.173.0-alpha.4.1`，只是当时环境，不承诺其他版本兼容。模板安装需合并并审查信任，不能上传个人完整配置、备份、登录信息或信任记录。

## 4. 构建环境和复现边界

正式配置的 pioarduino Git 平台未固定提交，ArduinoJson 为 `^7.0.0`。最近成功使用：

| 项目 | 实际值 |
|---|---|
| PlatformIO | `%USERPROFILE%\.platformio\penv\Scripts\platformio.exe`，Core `6.2.0.post1` |
| 缓存根 | `C:\pio` |
| 平台 | `C:\pio\platforms\espressif32`，`55.03.311` |
| Arduino / ArduinoJson | `3.3.11` / `7.4.3` |
| 短路径 | `C:\oszso` 是当前工作区已有目录联接 |
| 临时目录 / 最近串口 | `C:\t` / COM5 |

前阶段使用临时 `platformio.web-check.ini`，与正式配置相同，仅 platform 为 `C:/pio/platforms/espressif32`。该文件已删除，**不是仓库文件**，历史命令在缺文件时不可直接重跑：

```powershell
$env:PLATFORMIO_CORE_DIR = 'C:\pio'
$env:TEMP = 'C:\t'
$env:TMP = 'C:\t'
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -d C:\oszso -c C:\oszso\platformio.web-check.ini --silent
# 烧录时另加：-t upload --upload-port COM5
```

从零步骤在 [README](../README.md)。记录并固定工具链是下一阶段独立任务，本轮不改依赖。`C:\pio` 另有其他版本平台，不能随意选择最新目录。已见构建警告：USB 宏重复定义、栈大小宏被 SDK 覆盖、volatile 自增弃用。成功构建不等于无警告，build_flags 中栈大小不能视为最终生效值。

## 5. 验证工具：前提与副作用

以下是脚本参数形式，变量须自行填真实值。两个 Python 设备脚本已去除本机 URL 默认值，不传设备地址会显示用法并退出，不连接设备。

```powershell
node scripts/check_web.cjs "$playwrightModule"
python scripts/check_mcp_device.py "$deviceUrl"
python scripts/check_led_patterns.py "$deviceUrl"
# 可选第二参数：真实串口；会重启板子，依赖 pyserial
python scripts/check_led_patterns.py "$deviceUrl" COM5
node scripts/check_codex_bridge.cjs "$codexExe"
```

- `$playwrightModule` 是已有 Playwright 模块路径；使用本机 Edge（msedge），会覆盖 4 张 `assets/web-console-*.png`，它们是模拟 API 展示。
- `$deviceUrl` 是 `http://<实际开发板地址>`。MCP 脚本注入测试会话并改变状态，假设无其他活跃会话且终态约 3 秒失效。自定义时长或真实钩子会干扰断言，不能当无副作用健康检查。
- 灯效脚本暂存配置、写测试、预览，finally 恢复；不要同时修改网页配置，否则恢复会覆盖并发编辑。应启用 RGB，避免语音/按键覆盖。串口参数会重启并中断音频/会话；异常断电不能保证 finally 执行。
- `$codexExe` 为已安装客户端捆绑的真实引擎路径。脚本启动短时诊断 app-server，查工具与钩子，不启动模型任务，不是常驻桥接，也不等于真实审批 UI 测试。

## 6. 已知问题与未验证项

1. **版本/复现**：HEAD 和旧标签不含当前全部功能；版本号不一致；依赖未固定，干净安装未测。
2. **音质**：早期断音和识别不准，后续认可可用；缺定量报告，静默后续说与重复开启仍需回归。
3. **网页长期失联**：用户报告重启后恢复，已加 Wi-Fi 重连但无长期压力验证；根因不能断言仅为 DHCP 或 Wi-Fi，同步 HTTP/大页面对音频影响待测。
4. **客户端范围**：仅本地受支持会话；普通 ChatGPT、云端、macOS/Linux、其他版本待测。批准后的长工具可能直到 PostToolUse 才恢复灯；提问等用户回答不等于 PermissionRequest。
5. **重启/离线**：板子重启丢 RAM 会话，当前回合 resume 可能缺 start 被忽略，要下一轮消息重建。无即时离线熄灯保证，15 分钟失效不表示完成。
6. **硬件**：仅 RC003 和当前 GPIO48 板实测，不宣传所有 BLE 遥控器/GPIO38 兼容。
7. **安全**：无认证 HTTP、配置 AP 常开，仅可信网络；后续认证需另行设计。
8. **发布**：模板地址和截图标识已改为文档/合成示例。现有许可及图片来源记录原样保留，整体许可相容性与图片分发权未取得独立审定；本阶段为源码快照，不附第三方固件或编译二进制。

## 7. 下一步与回归要求

下一位 AI 首先读本文件及 [DECISIONS](DECISIONS.md)，只读核对 Git 和源码指纹；有差异先列出，不可用历史 HEAD/旧标签覆盖工作区。用户已授权本阶段脱敏、提交、创建标签并推送；这不包含重构、升级依赖、重新烧录或自动开始下一功能。后续工作仍以用户最新指令为准。

发布准备已完成配置与截图脱敏，保留可用固件。后续优先完成工具链固定/干净环境复现与许可核对；不要以整理为由先重构网页或换 USB/BLE 库。

修改后按涉及链路至少回归：

- 冷启动、USB 重插：HID/媒体/UAC1 同时存在；BLE 配对、重连、电量未知/0%。
- 普通短按/长按/连发、TV、自定义左右修饰键/仅 Ctrl+Win、4 方案切换和重启保存。
- 语音按住、静默后续说、至少 10 秒、多轮松开再按、断链释放；快捷键不卡住，检查 dropped/shortWrites。
- 网页从 320 px 到桌面，键盘和映射无错位；语音无普通长按/双击选项。
- 本地灯独立色彩亮度、0 亮度、GPIO48、NVS、语音/按键/GPT 优先级。
- GPT 四状态/四灯效、完整次数、重复上报相位、多会话/迟到事件、预览恢复/失效；真实客户端批准、完成和停止。
- BOOT 清 Wi-Fi、RST 重启、路由器重连/地址变化、长期网页可达、录音与网页并发。

## 8. 阶段提交清单与排除规则

### 应纳入同一阶段提交

- 第 1 节全部 8 个跟踪源码修改和 7 个未跟踪 `src/` 文件，不可漏掉新增模块。
- 本轮 `README.md`、`docs/HANDOFF.md`、`docs/DECISIONS.md`。
- `integrations/codex/` 3 文件、`scripts/` 4 脚本，已做本机地址与标识脱敏。
- 4 张 `assets/web-console-*.png`，检查标识并保留模拟数据说明。
- 现有源文件、`platformio.ini`、NOTICE 和许可证保留原样；`.gitignore` 补充个人配置、依赖、音频与构建产物排除项。

### 排除或先审核

| 类别 | 入口和处理 |
|---|---|
| 本机设备 URL | `mcp-config.toml` 改为文档地址 `192.0.2.1`；两个 Python 设备脚本必须显式指定地址 |
| 模拟标识 | `scripts/check_web.cjs` 使用合成 MAC、`Example-WiFi` 和文档地址 `192.0.2.10`；4 张展示截图重新生成 |
| 缓存/二进制 | `.pio/`、`.pio-core/`、固件、ELF、构建日志不纳入源码提交；Release 固件附件另审许可 |
| 参考副本 | `_reference_mi_remote_gateway/`、`_reference_remote_mic_app/` 已忽略；不重复上传第三方仓库或固件 |
| 用户数据 | `src/remote_secrets.h`、`.env`、账号/令牌/密钥、NVS/Flash 导出、私人录音、串口日志、设备/MAC/路由器地址、未脱敏截图不直接提交 |
| 客户端配置 | `%USERPROFILE%\.codex\config.toml`、`hooks.json`、备份、auth/会话/信任记录不复制进仓库，只发审阅后模板 |
| 图片/付款信息 | 照片及内嵌头文件、Logo 核对权利；`assets/appreciation.png` 是用户先前要求公开的赞赏码，发布前再审公开范围 |
| 第三方授权 | 保留 GPL 来源和许可证，核对整体相容性；不上传无分发权的第三方固件、图片或代码 |

`.gitignore` 已补充 `.env`、`.codex/`、依赖目录、备份及音频/二进制排除项。未忽略不等于可公开，仍应采用明确文件清单提交。历史也需检查，删当前文件不等于清历史；本轮不改写已有公开历史，也不声称完成全面秘密审计。

### 固定方式

将可用源码、集成、工具、脱敏截图和文档形成新提交，说明：`Snapshot verified gateway with configurable AI status lights`。提交使用 GitHub noreply 作者地址，避免新增公开私人邮箱；历史作者信息不在本轮改写。

在该新提交上创建带说明的 `v0.5.0-snapshot.1`，注明 Windows/RC003/GPIO48 实测范围及复现限制，不给旧 `e23a1d9` 冒充打标。若后续改运行源码，先核对指纹并补相关回归，再更新记录。是否成功上传需以远端 main 和标签实际指向的 SHA 为准。
