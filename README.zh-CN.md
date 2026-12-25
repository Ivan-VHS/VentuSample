# VentuSample — 离线音频与采样工作站

<!-- README_LANGUAGE_SWITCHER -->
**语言：** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> 项目总览：[Ivan-VHS 项目组合索引](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

![VentuSample — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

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
