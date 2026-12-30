# VentuSample：原生音乐与采样工作站

![VentuSample — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** 作品集采用统一的视觉外壳；每个产品自身的用途、技术边界、成熟度与身份仍是首要准则。

**设计声音。固定输入。离线渲染。可重复复现。**

VentuSample 是一款用于确定性采样生成与离线音频处理的工作站。Seed、配置文件和参数驱动原生 C11 DSP 层及 C++20 音频核心；引擎输出有界 PCM16 WAV 资源和版本化音色包清单。可选的 Qt 6 桌面界面用于配置工作流，但不会把引擎变成实时音频主机。

[构建与试用](#构建与验证) · [功能矩阵](docs/FEATURES.md) · [架构](docs/ARCHITECTURE.md) · [Creative Session](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md) · [CRATE 制作套件](docs/CRATE_PRODUCTION_SUITE.md) · [预设包](examples/hip-hop-presets/README.md) · [文档索引](docs/README.md)

## 功能

- **可重复生成。** Seed、参数和内置程序化风格配置支持重复生成受支持的渲染结果。
- **处理源音频。** 导入有界 mono/stereo PCM16 WAV，设置切片并按半音重采样。
- **构建节奏。** 组合 loop、旋律、鼓组和 bass，使用统一时间网格、swing 与受控变化。
- **离线处理。** 通过有界 DSP 图处理音频，并明确限制 wet/feedback、RMS 控制和 sample peak 保护。
- **导出可移植资源。** 写入 PCM16 WAV、版本化清单、指标和源元数据。
- **描述创作会话。** Creative Session v1 模型记录 seed、预设、时间信息、源哈希、许可 ID 和有序操作。自动采集和 UI 持久化仍是独立的实现任务。
- **可选桌面端。** Qt 6 Widgets 应用为可选项；不依赖 Qt 也可构建可移植核心。

## 格式与执行边界

| 表面 | 契约 | 边界 |
|---|---|---|
| 预设 | `ventusample.preset.v1` | 经 schema 验证的设置 |
| 音色包交换 | `ventusample.pack.v1` / `v2` | JSON 清单与 WAV 资源 |
| 渲染音频 | RIFF PCM16 stereo WAV | 有界本地文件输出，并带 peak/RMS 元数据 |
| 音频脚本 | Ventu Audio Script v1 (`.vas`) | 声明式离线 DSP 链计划，不是通用运行时 |
| 插件层 | 原生离线 DSP 图 | 不提供实时 VST/AU 托管 |

VentuSample 不是 DAW、实时音频引擎、VST/AU 主机、云端渲染器或硬件音频驱动。它不会在后台录音，不会隐式控制设备，也不会发送后台网络遥测。

## 构建与验证

**要求：** CMake 3.21+、C++20 编译器，以及用于 C11 DSP 层的 C 编译器。Qt 6 Widgets 可选。Linux 推荐使用 Ninja。

检测到 Qt 6 时构建桌面应用：

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

Qt 6 工作站提供离线生成、源采样控制、MIDI 导出、preset slots、audio-suite dialogs、stochastic routing、plug-in 管理、输出文件和生成诊断。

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

只有检测到 Qt 6 Widgets 时才会生成桌面目标。core-only 构建是可移植的基线配置。标准开发流程见 [CONTRIBUTING.md](CONTRIBUTING.md)。

## VentuSample Studio 界面

下图是 VentuSample Studio 界面的实际截图。工作流图仅作为辅助示意，不代表支持实时播放或外部插件托管。

![VentuSample Studio UI 截图](assets/screenshots/ventusample-studio.png)

![VentuSample 离线制作工作流](assets/readme/workflow.svg)

## 架构与证据

处理路径明确且可检查：

```text
Seed + profile + parameters
          |
          v
Deterministic generator
          |
          v
Offline C11 DSP layer
          |
          v
C++20 audio core
          |
          +------> PCM16 WAV assets
          |
          +------> Versioned pack manifest
```

可选 Qt 界面负责配置输入并呈现结果，不拥有渲染语义。[架构](docs/ARCHITECTURE.md)、[功能矩阵](docs/FEATURES.md)、[ADR](docs/adr/README.md)和[数学追溯索引](math/README.md)定义模块职责、格式与数值证据。

## 音频引擎文档

- [CRATE 制作套件](docs/CRATE_PRODUCTION_SUITE.md) — 有界制作工作流。
- [Hip-hop 预设包](examples/hip-hop-presets/README.md) — 用于采样生成的确定性起点。
- [MIDI 与重采样](docs/MIDI_AND_RESAMPLING.md) — 时间与音高处理。
- [插件](docs/PLUGINS.md) — 离线 DSP 扩展边界。
- [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md) — 研究与实现状态。

修改引擎、DSP 图或音色包格式前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。VentuSample 采用 [Apache-2.0 License](LICENSE)。

**确定性输入。有界处理。明确格式。离线渲染。**
