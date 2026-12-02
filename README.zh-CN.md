![Ivan-VHS / VentuSample](assets/ivan-vhs-brand.svg)

# VentuSample

**从随机种子到声音，创作过程始终由你掌控。**

VentuSample 是一款面向 Beatmaker、采样包创作者和声音设计师的离线程序化采样工作站。固定种子生成、制作风格配置、受限 WAV 编辑、半音重采样和离线 DSP，可将明确的参数集转化为可重复生成的立体声 PCM16 WAV 文件及带版本信息的采样包。

**适用场景：** 需要可控素材和可重复变化的制作人；它不是实时 DAW，也不提供自动曲风识别。

**标志性流程：** `种子 → 塑形 → 渲染`

- 使用明确的随机种子、参数和风格配置生成可重复的音频素材。
- 以受限信号路径离线切片、重采样和处理音频。
- 导出带版本化清单、可供检查的 WAV 采样包；导入素材的来源权利仍由使用者负责。

[功能概览](docs/FEATURES.md) · [嘻哈预设采样库](examples/hip-hop-presets/README.md) · [素材来源与许可](docs/SOURCE_INTEGRATION.md)

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

---

## 实现状态与证据

当前项目契约将以下能力标记为已实现：带 seed 的程序化生成（14 个内置风格配置）、有界 PCM16 立体声 WAV 导入/导出、四切片放置、半音重采样、可复现变体、版本化 Reaper 音色包交换以及离线 DSP 路由。

Qt 6 桌面目标和 genre-contract v1 的状态为 `PARTIAL`。桌面源代码和构建目标已经存在，但 GUI 构建仍单独受 Qt 可用性和 desktop CI 通过情况约束。风格配置提供确定性符合度评分和可选的严格渲染验证；它们不会自动识别音乐流派。渲染始终为离线处理。

| 领域 | 状态 | 边界 |
|---|---|---|
| Seed 生成、PCM16 WAV 工作流、音色包交换和离线 DSP 图 | `DONE` | 有界离线渲染 |
| Qt 6 Widgets 桌面端和 genre-contract v1 | `PARTIAL` | 独立桌面构建门槛及可选风格验证 |
| 实时 DAW、VST/AU 托管和自动流派识别 | 不在范围内 / 尚未交付 | 不宣称具备实时宿主或自动识别引擎 |

`DONE` 要求已有交付代码及相关验证。`PARTIAL` 表示仅交付了明确限定的部分。`STUB` 表示占位实现，`MISSING` 表示仓库中不存在，`DEPRECATED` 表示已被替代。详见[功能矩阵](docs/FEATURES.md)和[架构](docs/ARCHITECTURE.md)。

## 从灵感到成品采样

- **基于种子的生成。** 根据参数和已记录的声音配置生成确定性的立体声音频，涵盖嘻哈及相关风格。
- **采样唱片箱式构建。** 重组黄金时代质感，塑造加权鼓组音色，并生成可控变化。
- **采样编辑。** 导入和导出受限 PCM16 WAV 素材，放置四个切片，并按半音进行重采样。
- **离线 DSP。** 通过有界 wet/feedback 参数、RMS 匹配和采样峰值保护构建处理图。
- **可移植音色包。** 通过 ventusample.pack 版本化格式交换清单与 WAV 资源。
- **可选桌面工作流。** 安装 Qt SDK 时使用 Qt 6 Widgets 应用，也可以在没有 Qt 的情况下构建可移植核心。

## 可预测的信号路径

种子、配置与参数进入确定性生成器。C11 DSP 层和 C++20 核心塑造结果，随后输出受限 PCM16 WAV 素材与版本化音色包清单。桌面界面用于配置流程，不会将引擎变成实时音频主机。

VentuSample 不是实时 DAW、VST/AU 主机、云服务或硬件音频驱动。所有渲染均为离线处理。音频管线不包含后台录音、网络遥测或隐式原生库加载。

## 构建工作站

**环境要求：** CMake 3.21+、C++20 编译器，以及用于 C11 DSP 层的 C 编译器。Qt 6 Widgets 为可选依赖。Linux 推荐使用 Ninja。

~~~sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

不使用 Qt 构建可移植核心：

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

只有检测到 Qt 6 Widgets 时才会生成桌面目标；否则请使用可移植核心构建。

## 探索音频引擎

[功能](docs/FEATURES.md) · [Sound Truth 职责 v1](docs/SOUND_TRUTH_DUTIES_V1.md) · [CRATE 制作套件](docs/CRATE_PRODUCTION_SUITE.md) · [嘻哈预设音色箱](examples/hip-hop-presets/README.md) · [架构](docs/ARCHITECTURE.md) · [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md) · [MIDI 与重采样](docs/MIDI_AND_RESAMPLING.md) · [插件](docs/PLUGINS.md) · [文档索引](docs/README.md)

格式与扩展点详见[源码集成与许可](docs/SOURCE_INTEGRATION.md)。

## 创作准则

确定性的输入。有界的处理。明确的文件格式。离线渲染。不进行隐藏录音、隐式设备控制或后台网络活动。

修改引擎或音色包格式前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。VentuSample 采用 [Apache-2.0 License](LICENSE)。

