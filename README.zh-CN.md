# VentuSample

<p align="center"><img src="assets/ivan-vhs-brand.svg" alt="Ivan=VHS — VentuSample" width="100%"></p>


## 🧸 儿童小课堂

**这是什么？** VentuSample 是一个小型声音工作室。它根据参数生成音频采样，并在电脑上离线处理声音，不需要实时音频引擎。

**怎样开始？** 先阅读上面的 **Build and try** 并按步骤操作。想再次得到相同结果，请保存 seed 和参数。

**请记住：** 这是离线采样生成器，不是实时 DAW、插件主机或硬件音频驱动。预设是一份配方，不是一段录音。

**小词典：** sample = 一小段声音；seed = 用来重复生成的起始数字；offline = 在电脑上生成文件。


<p align="center">[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>

VentuSample 是一款程序化音频工作站，通过确定性生成与离线 DSP 创建和打磨采样素材。C++20 音频核心、C11 DSP 层以及可选的 Qt 6 桌面界面，将声音设计组织成清晰可控的流程：从随机种子与声音配置，到最终 WAV 音频素材。

它专注于有意识的声音创作，而不是假装自己是一台实时 DAW。每次渲染都在线下完成，处理范围有界，输出格式明确。

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

## 从灵感到成品采样

- **基于种子的生成。** 根据参数和已记录的声音配置生成确定性的立体声音频。六个独立随机流分别控制节奏、音高、包络、噪声、调制和微时序。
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
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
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

[功能](docs/FEATURES.md) · [CRATE 制作套件](docs/CRATE_PRODUCTION_SUITE.md) · [嘻哈预设音色箱](examples/hip-hop-presets/README.md) · [架构](docs/ARCHITECTURE.md) · [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md) · [MIDI 与重采样](docs/MIDI_AND_RESAMPLING.md) · [插件](docs/PLUGINS.md) · [文档索引](docs/README.md)

格式与扩展点详见[源码集成与许可](docs/SOURCE_INTEGRATION.md)。

## 创作准则

确定性的输入。有界的处理。明确的文件格式。离线渲染。不进行隐藏录音、隐式设备控制或后台网络活动。

修改引擎或音色包格式前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。VentuSample 采用 [Apache-2.0 License](LICENSE)。
