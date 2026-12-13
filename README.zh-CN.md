# VentuSample

![VentuSample — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** 本项目属于采用统一视觉外壳的工程作品集；VentuSample 的音频制作身份与声音数据语义仍为首要准则。[作品集品牌规范](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md)。

**确定性离线音频生成、采样处理与制作工作站。**

VentuSample 使用显式 seed、风格配置和有界参数生成可重复的 loop、chop、beat 与制作素材。可移植引擎由 C11 DSP 组件和 C++20 核心组成；检测到 Qt 6 时还可构建原生桌面工作站。

[![CI](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml)
[![Quality and repeatability](https://github.com/Ivan-VHS/VentuSample/actions/workflows/quality-repeatability-native.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/quality-repeatability-native.yml)
[![CodeQL](https://github.com/Ivan-VHS/VentuSample/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/codeql.yml)

## 制作工作流

一次生成会话由 seed、风格配置和有界参数组成。引擎渲染本地音频缓冲区，并将音频文件与版本化元数据一起导出。

- 生成 melody、drums、bass 和乐句级变化。
- 导入受限 PCM16 WAV，并将源音频切分为四个 slice。
- 按半音重采样，并显式控制 pitch/speed 耦合。
- 应用离线滤波、饱和、压缩和 seeded effects routing。
- 分析 peak、RMS、crest 与 gated integrated loudness。
- 导出 PCM16 WAV 和 pack manifest。
- 保存版本化 creative-session 与 preset 数据。

CRATE 将制作流程划分为 Crate、Chop、Pocket、Drum、Loop、Arrangement、Texture、Beat Routing、Mix 和 Print。

## 音乐时间轴与作品结构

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

当前音频契约是离线渲染。本文档不声称已有实时 DAW 引擎、现场录音路径、VST/AU host、云服务或硬件音频驱动。只有当 transport、track processing、device lifecycle 和对应测试进入仓库后，才能将多轨或实时工作流描述为已实现。

## 环境要求

- CMake 3.21+。
- C11 和 C++20 编译器。
- Git。
- 可选桌面目标需要 Qt 6 Widgets。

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

若未安装 Qt 6 Widgets，portable core 仍可构建，但不会生成桌面可执行文件。

## CMake 选项

- VENTU_BUILD_DESKTOP：检测到 Qt 6 时构建 Qt 工作站。
- VENTU_BUILD_TESTS：配置生成器与契约测试。
- VENTU_ENABLE_SANITIZERS：使用 GCC/Clang 启用 ASan 和 UBSan。
- REAPER_SOURCE_DIR：为可选 expression integration 指定本地 Reaper checkout。

不会自动下载 peer repository。

## 文档与许可证

- [电影化编曲与音乐时间轴 v1](docs/CINEMATIC_ARRANGEMENT_V1.md)
- [架构与音频契约](docs/ARCHITECTURE.md)
- [功能矩阵](docs/FEATURES.md)
- [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md)
- [Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md)
- [DSP、MIDI 与 resampling](docs/MIDI_AND_RESAMPLING.md)
- [Hip-hop preset collection](examples/hip-hop-presets/README.md)
- [文档索引](docs/README.md)
- [贡献指南](CONTRIBUTING.md)

许可证：[Apache-2.0](LICENSE)。

## 新手资源

- [入门指南](GETTING_STARTED.zh-CN.md)
- [常见问题](FAQ.zh-CN.md)
