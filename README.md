# FluidCursor

[![Build Windows x64](https://github.com/lyfiiu/FluidCursor/actions/workflows/build.yml/badge.svg)](https://github.com/lyfiiu/FluidCursor/actions/workflows/build.yml)
[![Release](https://img.shields.io/github/v/release/lyfiiu/FluidCursor)](https://github.com/lyfiiu/FluidCursor/releases/latest)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

轻量、极致丝滑的 Windows 动态变形指针与流光拖尾桌面工具 — **快速移动时箭头顺滑融进流线拖尾，停下来再自然舒展恢复为箭头**。

A lightweight Windows cursor overlay built with **C++23 and 2D signed distance fields**. The pointer melts into a tapered trail during fast motion and smoothly returns to its resting shape when you stop. CPU tile rendering and optional Direct3D 11 compute acceleration work together on the same frame.

**Interface languages / 界面语言:** 中文、English、Deutsch、Español、Français、Italiano、Português、Русский. Choose a language in Settings or follow Windows automatically. [Add or edit translations](locales/README.md).

![FluidCursor Morph & Theme Preview](preview.png)

> 离线预览依次展示 **极简雾银 × Skydive 圆角箭头 × 彗星流光**、**冰蓝流光 × 经典带柄箭头 × 霓虹丝带**、**自定义 HEX 霓虹粉 × osu! 圆环准星 × 光点尾迹**、**墨曜高反差 × 极简光点**、**冰蓝流光 × 锐利闪电指针 × 流体虹彩** 以及 **黑白自适应 × 折纸飞机** 的速度变形全过程。

![FluidCursor Multi-Shape & Custom Style Showcase](shapes_preview.png)

> 第 3 行展示文字竖线（I-Beam）快速移动时平滑收拢融入拖尾，第 4 行展示浏览器和应用中的抓手从张手到握拳的连续形变。

### 设置面板预览 / Settings UI

| 外观预设 / Appearance | 手感微调 / Motion | 引擎与系统 / Engine |
| :---: | :---: | :---: |
| ![Appearance Settings](docs/ui_appearance.png) | ![Motion Settings](docs/ui_motion.png) | ![Engine Settings](docs/ui_engine.png) |

---

## 核心特性 / Highlights

- **统一 SDF 液态变形融合**
  - **跨应用抓手**按图案识别浏览器和桌面软件中的张手、握拳指针，支持 Chromium、Qt 等常见手形。按下主键时仅收拢手指，掌心位置和尺寸保持不变，松开后跟随应用指定的指针恢复。图案不匹配、应用自行绘制鼠标或系统拒绝隐藏时，保留原图标。关闭「移动时隐藏原生指针（融合）」后仅显示拖尾。
  - 完整适配 **标准箭头、小手、文字输入竖线（I-Beam）、四向窗口拉伸箭头（`↔` / `↕` / `↖↘` / `↗↙`）、精密十字准星、四向移动箭头、后台加载旋转环（`AppStarting`）与忙碌加载旋转环（`Wait`）**，打开软件或后台加载转圈时不再突兀切回原生光标；非标准应用自定义光标（如画笔、特殊游戏准星）自动保留原生显示。
  - **跨形态丝滑过渡**：不同形态切换时在 2D 距离场中连续液态形变（带 145ms 三次缓动与中途折返无跳变倒带）；窗口边缘滑向四角时，双向拉伸箭头直接沿最短角顺滑旋转对准。
  - **斜边质心液态变形 & 零微移晃动**：低速或轻微左右瞄准时箭头绝对锁定默认倾角、零尾迹不晃眼；高速甩动时箭头前端与底座同步向**斜边视觉质心**收拢融进拖尾，停下按顺/逆时针弧线自然旋正。
  - **两种拖尾物理引擎 + 最高 128 节点向心样条**：默认采用速度驱动平滑拖尾，也可在设置中一键切换 **物理运动模糊拖尾**（按帧间位移与帧间隔物理映射拖尾长度）；轨迹升级为 **向心 Catmull-Rom 样条（最高 128 节点）**，彻底消除大幅快甩时的段落感。
- **现代 Fluent 设置面板、游戏画质式预设与深度自定义**：
  - **现代 Win11 Fluent 左侧导航面板**：自动适配系统深浅色模式，分为「外观预设 / 手感微调 / 引擎与系统」三页，内置实时 SDF 渲染图形预览卡片（指针与拖尾预览与桌面实际渲染 100% 一致）、自定义现代滑块与胶囊开关。
  - **5 套完整视觉预设 + 自动「自定义」联动**：内置 `冰蓝流光`、`极简雾银`、`霓虹流体`、`墨曜高反差`、`黑白自适应` 5 套完整视觉/手感预设（一键同步配色、指针、拖尾、动画与特效）；修改下方任意视觉或手感参数时自动切入 `自定义` 并完整保留当前配色，像游戏画质设置一样直观透明。
  - **8 种指针模式（含原生指针与自定义皮肤）**：`skydive`（圆角无柄箭头）、`classic`（经典带柄锐角箭头）、`osu`（osu! 圆环准星）、`dot`（极简悬浮光点）、`paperplane`（双色折纸飞机）、`lightning`（锐利电光闪电指针）、`native`（保留 Windows 原生系统指针并仅叠加流光拖尾）、`customskin`（支持直接导入 `.cur` / 动态 `.ani` / `.png` 自定义皮肤，并自动识别 Bibata、W11-CC 等光标包同目录全套形态）。
  - **独立开关拖尾与变形 + 实时硬件反色 + 静止呼吸光效**：支持独立关闭/开启「启用流光拖尾」与「移动变形融合」；内置基于 Windows 1-bit 硬件 XOR 掩码的 **实时硬件反色**（自动随背景逐像素实时反色，带 1px 高对比描边防中灰隐身）；支持柔和的 **静止呼吸光效**。
  - **37 种系统与应用光标形态 + 0 延迟硬件指针**：完整适配标准箭头、小手、I-Beam、四向缩放、抓手/握拳、浏览器中键滚轮平移、缩放镜、表格与角标等 37 种形态；支持全程 0ms 硬件指针（本机自动匹配显示器原生 DPI）及 Parsec/RDP 远程自动 0 延迟切换。
  - **5 种拖尾风格 + 3 项高速特效**：`comet`（液态彗星流光）、`neon`（霓虹辉光丝带）、`beads`（osu! 光点尾迹）、`minimal`（极细轻盈丝线）、`fluid`（流体虹彩涡流），支持独立开关 **速度分级配色 / 空间斩击 / 火花粒子**。
  - **晃动鼠标放大定位 + 截图自动隐藏 + 设置面板可视化修改快捷键**：支持防高频点击误触的晃动放大定位、一键在截屏/录屏中隐藏指针叠层（`WDA_EXCLUDEFROMCAPTURE`）、在设置面板点击直接录制修改全局快捷键、以及按前景进程名自动暂停的 `disabledProcesses` 黑名单。
  - **多平台与 8 语言支持**：内置简体中文、English、Deutsch、Español、Français、Italiano、Português、Русский 8 种界面语言；仓库同时收录原生 Swift + Metal 的 [macOS 版移植](macos/)。
  - **隐藏系统托盘图标 & 平滑静止自动隐藏**：支持一键隐藏托盘图标与 1 ~ 30 秒无操作渐隐恢复，隐藏期间 0% CPU / 0% GPU。
- **渲染与性能**
  - **CPU 与 GPU 可以同时工作**。程序将画面划分为 16×16 像素的图块，只绘制指针、拖尾和点击波纹覆盖的部分。火花由 CPU 最后统一合成。
  - **按轨迹范围更新窗口**。日常移动使用一个透明窗口，大幅甩动时将轨迹拆成多个互不重叠的区域，通过 `UpdateLayeredWindow` 提交。静止形态平移时可复用已经绘好的指针。
  - **按需加载 Direct3D 11**。计算着色器在构建时编译并嵌入程序。启用 GPU 会额外占用驱动和缓冲区内存，空闲时释放较大的图块缓冲区。
  - **原生兼容 Win11 自动隐藏任务栏**：为叠层窗口设置 `NonRudeHWND` 属性并在自动隐藏任务栏边缘自动留出 1px 触发间隙，在最大化/全屏软件下依然可顺畅呼出任务栏。
- **全面系统界面覆盖与防丢光标守卫**：
  - **免提权直通任务栏与系统设置**：通过实机 `GW_HWNDPREV` 实时 Z-Order 与 `GetWindowBand` 精准判断，不再对 Win11 任务栏、系统托盘弹窗、Windows 设置、微软商店、计算器、终端等普通同级系统界面误退让。
  - **内置一键系统界面覆盖（UIAccess，无需安装 Windows SDK）**：在设置面板点击按钮即可自动将 `uiAccess="true"` 清单嵌入并本机自签名安装到 `C:\Program Files\FluidCursor`，合法进入 `ZBID_UIACCESS` 层级直接覆盖开始菜单、Win11 控制栏、系统输入法选字框与打开方式窗口，并支持随时一键彻底卸载与清理证书。
  - **内核阻塞守卫进程（`--cursor-guardian`）**：平时 0% CPU 休眠等待，即便被任务管理器强杀也会在 1ms 内自动调用 `SPI_SETCURSORS` 还原全部系统鼠标图标；另附 `restore_cursor.ps1` 一键恢复脚本。

---

## 快速上手 / Quick Start

1. 前往 [Releases](https://github.com/lyfiiu/FluidCursor/releases/latest) 下载对应系统安装包：
   - **Windows 10/11 (x64)**：下载 `FluidCursor-win64-portable.zip` 解压后运行 `FluidCursor.exe`
   - **macOS 14+ (Apple Silicon & Intel 通用版)**：下载 `FluidCursor-macos-universal.zip` 解压后打开 `FluidCursor.app`（详细说明与源码见 [macos/README.md](macos/README.md)）
2. Windows 启动后出现在右下角系统托盘（若程序已在运行，再次双击可直接唤出设置面板）。
3. 全局快捷键：
   - **`Ctrl + Alt + M`**：一键暂停 / 恢复动态变形特效
   - **`Ctrl + Alt + S`**：随时打开设置面板（隐藏托盘图标后也能快速唤出）
4. **双击右下角托盘图标**打开原生图形设置面板，拖动滑块与调色盘实时生效；**右键托盘图标**可快速切换主题、指针/拖尾样式、自动隐藏与开机自启。

### 选择渲染方式

按 `Ctrl + Alt + S` 或双击托盘图标，在设置窗口左侧切换至 **「引擎与系统」**，即可一键切换三种渲染模式，更改立即生效并保存到配置文件：

| 模式 | `cpuRendering` | `gpuAcceleration` | 工作方式 |
| --- | --- | --- | --- |
| **CPU + GPU 混渲（推荐）** | `true` | `true` | 默认。小范围移动由 CPU 处理，大幅高速拖尾由两者同帧分块协作（约 11 MB 显存，4K 流体千帧流畅）；显卡忙或未就绪时由 CPU 无缝补完当前帧。 |
| **仅 CPU** | `true` | `false` | 全部图块由 CPU 绘制（约 5 MB 内存，0 显存），关闭 GPU 时卸载 `d3d11.dll`，适合极致轻量与办公省电场景。 |
| **仅 GPU** | `false` | `true` | 优先由 GPU 计算着色器绘制图块，CPU 仅负责轨迹准备与合成，显卡满载或超时自动回退 CPU。 |

### 系统要求

- Windows 10 (1803+) / Windows 11 64-bit
- GPU 加速需要支持 Direct3D 11 功能级别 11_0 的硬件。仅使用 CPU 渲染时无需该功能。

---

## Windows x64 便携版自动更新

建议从 **FluidCursor.AutoUpdate.exe** 启动，需安装 .NET 10 x64 运行时。此版本的 FluidCursor.exe 也会调用同目录的更新器。在本版本中重新开启「开机启动」会将启动项指向启动器。UIAccess 安装版和管理员运行不走该更新流程。macOS 使用[独立的 Swift 更新器](macos/README.md)。

- 首次运行 5 秒后检查 GitHub 最新正式版，之后每 24 小时自动检查一次。上次检查时间保存在同目录的 .last-update-check，重启应用会沿用剩余间隔。找到较新版本后，下载 Windows 便携 ZIP 到内存并比对 GitHub API 的 SHA-256。正常退出后核对程序产品和版本，更新主程序及语言包，下次启动生效。不会自动运行下载的脚本。摘要校验依赖同一 GitHub 发布源。
- 在程序旁创建名为 `disable-auto-update` 的空文件即可禁用，删除后重新启动即可恢复。托盘菜单「检查更新」可随时手动检查，检查和下载时显示进度状态。校验通过后，同一位置变为「更新并重启」，点击后正常退出、安装并重新启动。若直接退出则安装后保持关闭。禁用自动更新时保留原来的手动检查功能。如果安装了未集成更新器的版本，可继续通过独立启动器自动更新，但托盘菜单取决于主程序版本。可在程序目录查看 `update.log` 中的最近更新结果或错误。
- 根据新包模板补全配置，按当前源码中的类型、取值范围及兼容规则修复配置。将 `recoveryStyle` 或 `keepArrowOrientation` 迁到 `morphAnimation`，移除明确停用的 `hideSystemArrow` 和 `directionalRecovery`。保留合法值与未知字段。未来若引入新命名或更改校验范围，需同步修改 updater/Configuration.cs 并重新构建更新器。
- 配置相同则不写盘，配置缺失时自动创建，解析失败时取消升级。替换前的文件保存在同目录的 `.backup-*` 内，替换失败时尝试回滚。确认正常运行后可自行清理备份。
- 构建后在仓库根目录运行 `dotnet run --project tests/updater` 进行离线测试。追加 `-- --live` 可在 build 临时目录中验证真实发布包，不运行下载的程序。

## 配置参数 (`config.json`)

| 参数 | 默认值 | 说明 |
| --- | --- | --- |
| `cpuRendering` | `true` | CPU 参与图块绘制。和 `gpuAcceleration` 同时开启时协作绘制同一帧。 |
| `gpuAcceleration` | `true` | 启用 Direct3D 11 计算着色器。旧配置缺少这两项时默认双开，手动将两项均设为 `false` 时保留 CPU 渲染。 |
| `preset` | `"skydive"` | 快捷视觉预设：`skydive`（冰蓝流光）/ `mist`（极简雾银）/ `fluid`（霓虹流体）/ `obsidian`（墨曜高反差）/ `invert`（黑白自适应）/ `custom`（修改任意视觉或手感参数时自动切入自定义） |
| `cursorStyle` | `"skydive"` | 指针样式：`skydive`（圆角无柄）/ `classic`（经典带柄）/ `osu`（圆环准星）/ `dot`（悬浮光点）/ `paperplane`（折纸飞机）/ `lightning`（闪电指针）/ `native`（原生系统指针）/ `customskin`（自定义皮肤） |
| `enableTrail` | `true` | 是否渲染高速移动时的流光拖尾（可独立关闭） |
| `enableMorph` | `true` | 移动时是否将指针融化变形进拖尾（关闭后移动时保持完整光标形态） |
| `realInvertCursor` | `false` | 启用 Windows 1-bit 硬件 XOR 实时背景反色光标（`invert` 预设默认开启） |
| `breathingEffect` | `false` | 鼠标静止时呈现柔和的正弦呼吸微光脉动 |
| `customSkinPath` | `""` | 自定义光标皮肤路径（支持 `.cur` / 动态 `.ani` / `.png` 及同目录光标包自动匹配） |
| `trailStyle` | `"comet"` | 拖尾风格：`comet`（彗星流光）/ `neon`（霓虹丝带）/ `beads`（osu! 光点）/ `minimal`（极细丝线）/ `fluid`（流体虹彩涡流） |
| `morphAnimation` | `"grow"` | 变形与恢复动画：`grow`（顺势收展，默认）/ `spin`（经典弧线旋正） |
| `arrowSize` | `22.0` | 静止指针逻辑尺寸（DIP，自动按各屏幕 DPI 缩放） |
| `trailWidth` | `10.5` | 拖尾头部直径（DIP） |
| `trailDurationMs` | `175.0` | 拖尾存留时长（毫秒；在物理运动模糊模式下作为快门曝光倍率基准） |
| `trailOpacity` | `0.42` | 拖尾基础不透明度（`0.05` ~ `1.0`） |
| `speedColors` | `true` | 速度分级配色。拖尾从两侧的主题色渐变到白色中心，速度越快，白色区域越宽、拖尾越实。按 `Ctrl + Alt + S` 在「外观与高速特效」中单独开关。 |
| `arrowOpacity` | `0.94` | 静止指针不透明度（`0.20` ~ `1.0`） |
| `morphStartSpeed` | `240.0` | 开始变形融入拖尾的速度阈值（逻辑 px/s，低于此值零尾迹） |
| `morphFullSpeed` | `1050.0` | 完全融进拖尾的速度阈值（逻辑 px/s） |
| `slashEffect` | `true` | 空间斩击。高速时高光沿轨迹向后延伸，随速度加宽，两侧柔和淡出。可在设置的「外观与高速特效」中单独开关。 |
| `morphInMs` | `60.0` | 加速融入拖尾的过渡时间（毫秒） |
| `morphOutMs` | `120.0` | 停下恢复指针的过渡时间（毫秒） |
| `pauseInFullscreen` | `true` | 全屏游戏和独立播放器自动暂停。Chrome、Edge、Firefox 等常见浏览器的网页全屏继续显示流动指针，播放器主动隐藏指针时仍跟随隐藏。未识别的浏览器可关闭此项。 |
| `clickPulse` | `true` | 点击时微缩按压与柔和光环反馈 |
| `physicsMotionBlur` | `false` | 启用物理运动模糊模式（按真实快门曝光窗口与瞬时速度生成不拖沓的物理运动模糊拖尾） |
| `shakeToLocate` | `false` | 快速晃动鼠标时平滑放大指针便于在大屏/多屏下快速定位 |
| `excludeFromCapture` | `false` | 开启后通过 `WDA_EXCLUDEFROMCAPTURE` 在截图与录屏软件中自动隐藏自定义指针图层 |
| `hardwareCursorMode` | `false` | 开启后全程使用定制 32bpp ARGB（或 1-bit 硬件反色）硬件指针，本机自动按当前屏幕 DPI 1:1 渲染（物理 0ms 延迟，特效层仅绘制拖尾与点击波纹） |
| `autoHardwareCursorInRemote` | `true` | 检测到 Parsec 或 Windows 远程桌面（RDP）串流时自动切换 0 延迟定制硬件指针，远程跟手且永不丢鼠标 |
| `remoteCursorScale` | `0.55` | 远程桌面（Parsec / RDP）硬件指针缩放倍率（`0.20` ~ `2.50`），仅在远程会话中用于抵消客户端二次 DPI 放大 |
| `enableHotkeys` | `true` | 是否注册全局快捷键（关闭可彻底避免与其他软件快捷键冲突） |
| `toggleHotkey` | `"Ctrl+Alt+M"` | 暂停 / 恢复特效的全局快捷键（支持 `Ctrl`/`Alt`/`Shift`/`Win` + 字母/数字/`F1`~`F24`） |
| `settingsHotkey` | `"Ctrl+Alt+S"` | 打开设置面板的全局快捷键 |
| `hideTrayIcon` | `false` | 隐藏系统托盘图标（可按快捷键或再次运行 `FluidCursor.exe` 唤出设置） |
| `glowStrength` | `0.18` | 柔光外晕强度（`0.0` ~ `1.0`） |
| `sparkParticles` | `true` | 火花粒子。高速移动时，柔和的短光痕沿拖尾两侧散开，随拖尾时长衰减，最多同时显示 32 颗。可在设置的「外观与高速特效」中单独开关。 |
| `autoHideDelaySec` | `0.0` | 静止自动隐藏延迟（秒，`0` 为关闭，如 `3.0` 表示无操作 3 秒平滑渐隐） |
| `maxTrailNodes` | `48` | 轨迹样条节点上限（`12` ~ `128`，调高可消除快甩弧线段落感，低配核显可调低降负载） |
| `disabledProcesses` | `[]` | 进程黑名单数组（如 `["League of Legends.exe"]`），前台为指定窗口（含无边框全屏游戏）时自动暂停 |
| `customColor` | `"#DCE4F0"` | 自定义模式（`preset: "custom"`）指针主体 HEX 颜色 |
| `customAccent` | `"#7EC8FF"` | 自定义模式描边与拖尾光晕 HEX 强调色 |
| `customTrailColor` | `""` | 自定义模式拖尾核心 HEX 颜色（留空自动由主体色与强调色混合） |

---

## 一键覆盖开始菜单 / 控制栏 / 系统输入法（UIAccess 模式）

默认绿色便携版免安装即可覆盖任务栏、托盘弹窗、Windows 设置与日常应用；如果你还希望指针**直接渲染在开始菜单、Win11 控制栏与系统自带输入法选字框之上**，直接打开设置面板点击 **「一键启用系统界面覆盖」** 即可（内置原生 Win32 资源写入，**无需安装 Windows SDK 或任何外部工具**，仅在本地生成自签名证书并安装至 `C:\Program Files\FluidCursor`，随时可在设置中一键彻底卸载）。

设置面板和安装脚本都会保留安装目录中已有的 `config.json`。只有目标配置不存在时，才从便携版导入设置。更新时请直接运行新版安装脚本，先卸载会删除安装目录及其中的设置。

也支持通过脚本安装或卸载：

```powershell
powershell -ExecutionPolicy Bypass -File .\install_uiaccess.ps1
# 卸载与移除本地自签名证书：
powershell -ExecutionPolicy Bypass -File .\uninstall_uiaccess.ps1
```

---

## 从源码编译 / Build from Source

需要 .NET 10 SDK、Visual Studio 2022（含「使用 C++ 的桌面开发」工作负载）与 Windows 10/11 SDK：

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

编译产物输出到 `build\FluidCursor.exe`。离线预览和硬件指针图像都由 CPU 绘制。生成预览图可运行以下命令。

```powershell
.\build\FluidCursor.exe --render-preview preview.png --render-shapes shapes_preview.png
```

运行过 `build.ps1` 生成着色器头文件后，可在 Visual Studio 的 x64 开发者 PowerShell 中对比三种模式。测试比较画面像素，并统计离屏绘制与回读耗时，不涵盖桌面合成和显示延迟。

```powershell
Push-Location build
cl.exe /nologo /std:c++23preview /EHsc /O2 /MT /utf-8 /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Fehybrid_tiles.exe ..\tests\hybrid_tiles.cpp ..\src\config.cpp ..\src\motion_engine.cpp ..\src\sdf_rasterizer.cpp ..\src\gpu_tiles.cpp user32.lib
.\hybrid_tiles.exe --require-gpu
Pop-Location
```

---

## Code signing policy

- **Code Signing Service**: Free code signing provided by [SignPath.io](https://about.signpath.io), certificate by [SignPath Foundation](https://signpath.org) *(application submitted; portable releases also publish matching `SHA256SUMS.txt` checksums built transparently via GitHub Actions)*.
- **Team Roles**:
  - **Committers and reviewers**: [@lyfiiu](https://github.com/lyfiiu)
  - **Approvers**: [@lyfiiu](https://github.com/lyfiiu)
- **Build Integrity**: Official Windows release binaries are built exclusively from this public source repository via automated GitHub Actions workflows (`.github/workflows/build.yml`) on tagged releases, with manual maintainer approval required for every release signing request.
- **Privacy Policy** The Windows portable and macOS builds automatically check api.github.com and download newer releases from GitHub unless disabled via the disable-auto-update file. Manual checks remain available. No settings or telemetry are sent.
- **Security & Antivirus Notice**: Because FluidCursor uses documented Win32 APIs (`RegisterRawInputDevices`, `SetSystemCursor`) for mouse tracking and cursor replacement, unsigned builds may occasionally trigger heuristic warnings in Windows Defender. Users can verify `SHA256SUMS.txt` or build directly from source with `.\build.ps1`.

## License

[MIT](LICENSE)
