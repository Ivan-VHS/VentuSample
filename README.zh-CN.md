# VentuSample：原生音乐与采样工作站

![VentuSample — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** 作品集采用统一的视觉外壳；每个产品自身的用途、技术边界、成熟度与身份仍是首要准则。

**确定性离线音频生成、采样处理与制作工作站。**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · **简体中文**

## 功能

- 基于 Qt 6 Widgets 的原生桌面界面。
- 使用 C++20 和 C11 实现的程序化生成、采样处理和离线 DSP 核心。
- 面向 14 种嘻哈及相邻风格配置的可复现立体声节奏模式。
- 导入 PCM16、PCM24 和 IEEE Float32 WAV，可将每小节切分为 4/8/16/32 段并按半音移调。
- 导出带有 peak 和 RMS 元数据的 PCM16 WAV。
- 采样包清单、受限资源检查和确定性元数据对比。
- 如果安装了 .NET 10 SDK，可选用本地 C# 音乐引擎进行编曲和整曲渲染。

## 技术与环境要求

- CMake 3.21 或更高版本。
- C++20 和 C11 工具链。
- 原生桌面界面需要 Qt 6 Widgets。
- 可选的 C# 编曲与渲染引擎需要 .NET 10 SDK。

即使没有可选的 .NET SDK，也可以构建原生核心。仓库不包含神经网络权重；音乐引擎使用文档说明的程序化后端。

## 构建与测试

Ventu 现在包含一个可移植的 C++20 音乐坐标模块：每四分音符 960 tick、有界变速图、拍号变化、命名段落标记，以及音乐 tick 与音频帧之间的双向转换。这样可以规划长篇结构，而不必强行使用单一 BPM 或固定拍号。

这是时间坐标契约，并不表示已经具备完整编曲编辑器、自动转录或自动速度检测。现有离线渲染器和按帧寻址的音频路径保持不变，直到后续集成经过独立验证。

## 音频与文件契约

| 范围 | 当前契约 |
|---|---|
| 输入 WAV | PCM16、单声道或立体声、8–192 kHz、最大 128 MiB 和 2000 万帧 |
| Chopping | 四个 slice；半音重采样范围 -12 到 +12 |
| Variation | 显式或派生 seed；每四小节进行 phrase turn |
| Timing | 共享 swing、snare offset 和有界 micro-humanization |
| Processing | 离线滤波、饱和和 linked-stereo bus compression |
| Export | PCM16 WAV 与 pack manifest v2 |
| Analysis | Peak、RMS、crest 和 gated integrated LUFS |
| Presets | 版本化 ventusample.preset.v1 JSON 契约 |

Integrated LUFS 仅对时长至少 400 ms 的文件报告。Mastering pass 不强制指定响度目标，也不声称符合 EBU R128。程序化风格配置是原创参数组合，不是对特定艺人或录音的仿制。

## 示例 presets

| 文件 | 起始参数 |
|---|---|
| east-coast-pocket-93.json | 93 BPM，58% swing |
| boom-bap-crate-88.json | 88 BPM，62% swing |
| g-unit-knock-93.json | 93 BPM，56% swing |
| golden-era-chop-90.json | 90 BPM，60% swing |

Preset 保存参数方案，不包含音频文件或第三方采样。

## 本地播放与当前边界

在安装 Qt Multimedia 的 Qt 6 桌面版本中，Playback Deck 可播放用户选择的本地音频文件，并提供播放队列、播放/暂停/停止、上一首/下一首、seek、音量、输出设备选择、播放速度、shuffle/repeat、拖放和本地 M3U 播放列表。生成的 WAV 可直接从结果列表中试听。支持的编码格式取决于系统 Qt Multimedia 后端；波形预览目前只支持现有有界 PCM16 WAV 解码器可读取的文件。

Playback Deck 是本地试听界面，与确定性离线渲染器分离。它不提供现场录音、实时 DSP 回调、多轨 DAW 时间线、VST/AU 插件托管、云端流媒体或硬件音频驱动。没有 Qt Multimedia 时，portable core 和其余工作站仍可构建，只是不生成播放标签。

## 架构与当前边界

~~~text
seed + profile + bounded parameters
                 |
                 v
        generator and session model
                 |
                 v
       C11 DSP primitives + C++20 core
                 |
           offline rendering
                 |
          +------+------+
          v             v
       analysis    effects routing
          +------+------+
                 v
          PCM16 WAV + manifest
~~~

Qt 6 工作站提供离线生成、源采样控制、MIDI 导出、preset slots、audio-suite dialogs、stochastic routing、plug-in 管理、输出文件和生成诊断。

离线生成和渲染仍保持确定性，并与播放层分离。Playback Deck 使用 Qt Multimedia 的系统音频输出播放本地文件，提供最多 512 首曲目的队列、播放/暂停/停止、上一首/下一首、seek、音量、静音、播放速度、输出设备选择、shuffle/repeat、本地 M3U、拖放和 PCM16 WAV 波形预览。编码格式取决于系统 Qt Multimedia 后端；波形只适用于现有有界 PCM16 WAV 解码器能够读取的文件。它不是实时 DSP callback、现场录音、多轨 DAW transport、VST/AU host、云端流媒体或硬件音频驱动。

## 环境要求

- CMake 3.21+。
- C11 和 C++20 编译器。
- Git。
- 可选桌面目标需要 Qt 6 Widgets；Playback Deck 还需要 Qt 6 Multimedia。缺少 Multimedia 时，portable core 和其余桌面仍可构建，只是不包含播放窗口。

## 构建 portable core

此配置不需要 Qt：

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

## 构建 Qt 工作站

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

安装了兼容 Qt 6 后才会启用原生桌面目标。如果缺少可选的 .NET SDK，CMake 会报告跳过该音乐引擎。

## 项目边界

在这组项目中，VentuSample 负责音乐制作、采样生成、离线合成和音频渲染。其他应用可以使用导出的音频或经过审阅的采样包数据，而无需再嵌入另一套制作引擎。

## 文档

- [项目契约](docs/UNIFIED_PROJECT_CONTRACT.md)
- [节奏与渲染一致性](docs/QUALITY_MONOLITH_RHYTHM.md)
- [嘻哈预设示例](examples/hip-hop-presets/README.md)
- [快速入门](GETTING_STARTED.md)

## 参与和许可证

请参阅 [CONTRIBUTING.md](CONTRIBUTING.md)、[SECURITY.md](SECURITY.md) 和 [LICENSE](LICENSE)。
