# VentuSample — 离线音频与采样工作站

<!-- README_LANGUAGE_SWITCHER -->
**语言：** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> 项目总览：[Ivan-VHS 项目组合索引](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

![VentuSample — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

![VentuSample Studio 桌面界面截图](assets/screenshots/ventusample-studio.png)

> 当前 Studio 界面预览。

**IVAN-VHS / IMPERIAL NOIR & GLASS.** 本项目采用统一的作品集视觉外壳，同时保留 VentuSample 的音频制作身份与声音数据语义。[作品集品牌规范](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md)。

**确定性离线音频生成、采样处理与制作工作站。**


VentuSample 是一款用于程序化音频生成和离线处理的工作站。C++20 核心与 C11 DSP 层根据明确的参数、预设和 seed 创建并处理音频。可选的 Qt 6 桌面界面用于配置创作会话；渲染始终离线执行，并生成可检查、复用和分享的文件。

[快速开始](#构建工作站) · [功能矩阵](docs/FEATURES.md) · [CRATE 制作流程](docs/CRATE_PRODUCTION_SUITE.md) · [Hip-hop 预设库](examples/hip-hop-presets/README.md) · [架构](docs/ARCHITECTURE.md) · [文档](docs/README.md) · [English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md)

## 创建与处理音频

- **按 seed 生成。** 使用相同 seed、参数和 14 种已记录程序化风格之一，重复生成受支持的结果。
- **构建律动。** 生成循环、旋律、鼓组、低音和 one-shot 套件，并保持统一节奏与可控变化。
- **调整 pocket。** CRATE 工作流支持 60–190 BPM、50–68% swing，以及有界范围内的 snare 时间偏移。
- **处理源采样。** 导入受限的 mono/stereo PCM16 WAV，放置四个切片，并以半音为单位进行最多 ±12 半音的重采样。
- **离线处理。** 构建确定性的 DSP 路由，使用受限 wet/feedback、RMS 控制、滤波、饱和、立体声压缩和采样峰值保护。
- **测量结果。** 查看 peak、RMS、crest factor 和受支持的 integrated LUFS 测量。只有时长至少 400 毫秒的输出才会报告 integrated LUFS。
- **导出素材包。** 输出 PCM16 WAV 文件、版本化 ventusample.pack 清单及相关元数据。
- **使用 CRATE 流程。** 依次处理素材检查、切片、律动、鼓组、循环、编排、音色、路由、混音和导出。

WAV 输入边界：mono 或 stereo PCM16、8–192 kHz、最大 128 MiB、最多 2000 万帧。请参阅[功能矩阵](docs/FEATURES.md)了解当前支持范围。

## 构建工作站

**要求：** CMake 3.21+、C++20 编译器，以及用于 C11 DSP 层的 C 编译器。Qt 6 Widgets 为可选组件。Linux 推荐使用 Ninja。

### Qt 6 桌面应用

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

### 不依赖 Qt 的可移植核心

离线生成和渲染仍保持确定性，并与播放层分离。Playback Deck 使用 Qt Multimedia 的系统音频输出播放本地文件，提供最多 512 首曲目的队列、播放/暂停/停止、上一首/下一首、seek、音量、静音、播放速度、输出设备选择、shuffle/repeat、本地 M3U、拖放和 PCM16 WAV 波形预览。编码格式取决于系统 Qt Multimedia 后端；波形只适用于现有有界 PCM16 WAV 解码器能够读取的文件。它不是实时 DSP callback、现场录音、多轨 DAW transport、VST/AU host、云端流媒体或硬件音频驱动。

## 环境要求

- CMake 3.21+。
- C11 和 C++20 编译器。
- Git。
- 可选桌面目标需要 Qt 6 Widgets；Playback Deck 还需要 Qt 6 Multimedia。缺少 Multimedia 时，portable core 和其余桌面仍可构建，只是不包含播放窗口。

## 构建 portable core

此配置不需要 Qt：

```sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
```

只有检测到 Qt 6 Widgets 时才会注册桌面目标。没有 Qt 时，请构建可移植核心。

## 当前功能边界

VentuSample 不是实时 DAW、VST/AU 插件宿主、云音频服务或硬件音频驱动。它不提供实时录音、监听或音频设备路由。文档中的 mastering 分析范围有限，不会自动应用响度目标，也不认证符合 EBU R128。完整歌曲时间线、自动 transient 切片和专用多轨导出不属于当前已验证的功能范围。

Ventu Audio Script (.vas) 是用于描述受支持离线 DSP 计划的受限源格式，不是通用编程语言，也不是实时 callback 环境。

## 视觉系统

VentuSample 桌面界面采用 Ivan-VHS 产品共用的 **MORA** 设计系统。规范主题名称为 **MORA Light** 和 **MORA Dark**。主题变化只影响工作站界面，不会改变音频信号、渲染参数或导出的媒体文件。

## 文档

[CRATE 制作套件](docs/CRATE_PRODUCTION_SUITE.md) · [Creative Session](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md) · [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md) · [MIDI 与重采样](docs/MIDI_AND_RESAMPLING.md) · [插件](docs/PLUGINS.md) · [源集成](docs/SOURCE_INTEGRATION.md)

许可证：[Apache-2.0](LICENSE)。

## 新手资源

- [入门指南](GETTING_STARTED.zh-CN.md)
- [常见问题](FAQ.zh-CN.md)

## 仓库工程完整性
项目 0→100 验收地图见[工程完整性配置](docs/REPOSITORY_ENGINEERING_COMPLETENESS_V1.md)。路径与工作流机器契约见[repository-completeness.v1.json](repository-completeness.v1.json)。运行 `python tools/verify_repository_completeness.py` 进行检查。

## Ventu DAW v1：多轨工作流

Ventu DAW 在现有生成器中加入连接音频设备的多轨工作流：

- 创建音轨和 bus；将有界 PCM16 WAV 导入为时间线 clip。
- 在 clip 上保留多个 take，并选择当前活动 take。
- 通过明确选择的输出设备播放编排；输入与输出设备分开选择。
- 可 arm 音轨并从已选择的输入设备录制新 take。只有用户启动 transport 后才会开始录音。
- 控制通道 gain、pan、mute、solo、record arm 和输出 bus 路由；查看 master gain、peak/RMS meters。
- 通过关联的 true-peak 离线 mastering 路径将项目混音输出为 PCM16 WAV。
- 启用官方 Steinberg SDK host 时，可选加载原生 VST3 audio effects 并编辑归一化参数。

可移植 C++20 project graph 还支持 pre/post-fader sends、gain/pan automation lanes、有序 track/master insert chains，以及 processor latency/tail 报告。当前桌面 mixer 只暴露基本通道控制；send 和 automation 编辑器仍属后续 UI 工作。

### V1 未实现内容

当前版本是有限但真实的 DAW 基础，不代表与成熟 DAW 功能对等。桌面 UI 尚未提供 project save/load、崩溃恢复、undo/redo、波形绘制/编辑、clip 拖动/裁剪/淡入淡出、grid/snap、loop/punch 区域、MIDI 播放/录制/乐器、piano roll、send/automation 编辑器、原生 VST3 编辑器嵌入、插件状态持久化、自动插件延迟补偿、sidechain/multi-bus 插件布局或高质量采样率转换。

DAW 导入使用有界 PCM16 WAV loader，同一 session 中的 clip 目前必须共享项目采样率。音频设备 adapter 预分配固定 block，并避免在 QIODevice 方法中执行文件和 UI 工作；但 Qt 与 OS audio backend 尚未被认证为 hard-real-time。插件在进程内执行原生代码，只加载可信模块。

## 生成器工作流与音频契约

生成器将 seed、style profile 和有界参数组合为可重复的本地音频文件与版本化 pack metadata。在相同受支持实现下，相同输入和 seed 旨在产生相同结果。

支持的制作流程包括旋律、鼓组、bass 和乐句变化；4/8/16 小节 Composition Rework；四切片导入与半音重采样；Music DNA WAV 分析；MPC 网格重排；离线滤波、饱和、压缩和 seeded effects routing；电平分析与 PCM16 WAV manifest 导出。

| 区域 | 当前契约 |
|---|---|
| Generator source WAV | PCM16、mono/stereo、8–192 kHz、最多 128 MiB / 20M frames |
| DAW source clips | 通过现有 loader 载入有界 PCM16 WAV；同一 session 共享采样率 |
| Chopping | 四切片，半音重采样范围 -12 到 +12 |
| Variation | 显式或派生 seed；每四小节进行 phrase turn |
| Timing | drum/melody swing、snare offset 和有界 micro-humanization |
| Processing | 离线 generator DSP；DAW track/bus insert graph |
| Export | PCM16 generator packs + manifest v2；DAW offline master print |
| Analysis | Peak、RMS、crest、gated integrated LUFS；离线 mastering report 记录 interpolated true peak 与 limiter reduction |
| Presets | 版本化 `ventusample.preset.v1` JSON 契约 |

Generator 输出至少长 400 ms 时才报告 integrated LUFS。离线 DAW master-print 使用 linked true-peak limiter，尚不提供可配置的 programme-loudness target workflow，也不宣称符合 EBU R128 programme compliance。程序化 profile 是原创 pattern，不是对某位艺术家或录音的仿真。

## Starter presets

CRATE 工作流将采样创作拆分为 Crate、Chop、Pocket、Drum、Loop、Arrangement、Texture、Beat Routing、Mix 和 Print 等工作区。内置起始预设：

| 文件 | 参数 |
|---|---|
| east-coast-pocket-93.json | 93 BPM，58% swing |
| boom-bap-crate-88.json | 88 BPM，62% swing |
| g-unit-knock-93.json | 93 BPM，56% swing |
| golden-era-chop-90.json | 90 BPM，60% swing |

预设保存参数方案，不包含音频文件或第三方 samples。

## 架构与构建

```text
Generator:
seed + bounded parameters -> deterministic renderer -> offline DSP -> WAV + manifest

DAW:
WAV clips + takes -> track graph -> buses / sends / inserts -> master -> device output
                                                       -> offline bounce -> mastering -> PCM16 WAV
```

可移植 C++20 DAW graph 不依赖 Qt。桌面应用负责 Qt Multimedia device adapter 和 UI。VST3 host 是显式可选目标，不会隐式成为依赖，也不会自动下载 Steinberg SDK。

要求：CMake 3.21+、C11 与 C++20 编译器；Qt 6 Widgets/Multimedia 用于桌面 DAW；官方 Steinberg VST3 SDK 仅用于可选原生 host。

可移植核心：

```sh
cmake --preset portable-release
cmake --build --preset portable-release --parallel 2
ctest --preset portable-release
```

Qt workstation：

```sh
cmake --preset desktop-release
cmake --build --preset desktop-release --parallel 2
ctest --preset desktop-release
```

没有 Qt Multimedia 时仍可构建可移植引擎，但 desktop target 不包含 DAW tab。

可选 VST3 host 需要本地安装的官方 SDK：

```sh
cmake -S . -B build-vst3 -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_VST3_HOST=ON -DVENTU_VST3_SDK_ROOT=/path/to/VST3_SDK
cmake --build build-vst3 --parallel 2
```

当前 VST3 adapter 支持 audio-effect classes、一个 main mono/stereo bus、Float32 processing 和 normalized parameter updates；尚不支持 instruments、MIDI events、sidechain/multi-bus、vendor editor windows 或持久化插件状态。插件是原生可执行代码，必须可信。

## 安装、发布与文档

从仓库根目录使用包目录安装 Workstation 或独立组件：

```sh
python .ivhs-package-manager/installer.py
python .ivhs-package-manager/installer.py list
python .ivhs-package-manager/installer.py install <package-id> --target ~/Applications/VentuSample
python .ivhs-package-manager/installer.py verify --target ~/Applications/VentuSample
```

Qt 6 与 CMake 依赖由项目声明；缺失依赖会使安装停止。Windows x64 release workflow 要求精确的 `vX.Y.Z` tag 和显式确认，构建并校验 `VentuSample-windows-x64.zip` 与 `SHA256SUMS.txt`，然后创建 draft release 供人工审核。2026-12-22 时 Releases 仅有 `preview-2026-12-04`，无应用资产；Windows ZIP 尚不可下载。

更多资料：[DAW Engine v1](docs/DAW_ENGINE_V1.md)、[VST3 host contract](docs/VST3_PLATFORM_V1.md)、[feature matrix](docs/FEATURES.md)、[CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md)、[Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md)、[DSP/MIDI/resampling](docs/MIDI_AND_RESAMPLING.md)、[generation provider policy](docs/GENERATION_PROVIDER_POLICY.md)、[documentation index](docs/README.md)、[COMMAND_DECK.md](COMMAND_DECK.md)。

VentuSample 使用 [Apache-2.0](LICENSE)。更改生成逻辑、DSP 行为、preset schema 或 pack format 前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。
