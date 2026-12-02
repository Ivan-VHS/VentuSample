![Ivan-VHS / VentuSample](assets/ivan-vhs-brand.svg)

# VentuSample

**从 seed 到声音。每次渲染都可复现。**

VentuSample 是面向 beatmaker 和声音设计师的离线采样工作站。Seed、声音配置和显式参数驱动确定性生成、采样编辑与 DSP。输出为有界 stereo PCM16 WAV 素材和版本化 pack manifest，而不是实时音频会话。

**适合：** 需要可控起点、可重复变化和可移植 sample pack 的制作人。

**核心流程：** `Seed → 塑形 → 渲染`

[快速开始](#构建工作站) · [功能矩阵](docs/FEATURES.md) · [Hip-hop 预设库](examples/hip-hop-presets/README.md) · [CRATE 制作套件](docs/CRATE_PRODUCTION_SUITE.md) · [架构](docs/ARCHITECTURE.md)

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md)

---

## 可控地制作采样

- **基于 seed 生成。** 使用明确的 seed、参数和 14 种内置程序化风格配置重现生成结果。
- **塑造源素材。** 在明确边界内导入 mono/stereo PCM16 WAV，放置四个切片并按半音重采样。
- **构建律动。** 组合 loop、melody、drums 和 bass，使用共享时间网格、swing 和受控变化。
- **离线处理。** 通过具有明确 wet/feedback 限制的 DSP 图处理音频，并提供 RMS 控制与 sample peak 保护。
- **导出可移植音色包。** 输出 PCM16 WAV 素材和版本化 manifest，保留测量值和来源元数据。
- **桌面或核心构建。** Qt 6 Widgets 界面为可选项；portable engine 可在不依赖 Qt 的情况下构建。

程序化配置是原创 pattern 和声音设计起点，不是对特定艺人或录音作品的仿制。

## 实现状态

| 领域 | 状态 | 边界 |
|---|---|---|
| Seeded generation、有界 PCM16 WAV 工作流、四切片编辑、半音重采样、pack 交换和离线 DSP | `DONE` | 离线渲染 |
| Qt 6 Widgets 桌面目标和 genre-contract v1 | `PARTIAL` | 桌面构建受 Qt/CI 条件限制；genre 检查为 advisory 或 opt-in |
| 实时 DAW、VST/AU hosting、实时录音和自动流派识别 | 尚未交付 | 不属于当前 engine |

Genre envelope 对声明的约束进行评分，不会自动识别流派。离线母带处理为显式可选项，不宣称符合 LUFS/EBU R128。详见[功能矩阵](docs/FEATURES.md)和[母带信号路径](docs/MASTERING.md)。

## 构建工作站

要求：CMake 3.21+、C++20 编译器，以及用于 C11 DSP 层的 C 编译器。Qt 6 Widgets 为可选项。

在 Qt 可用时构建桌面目标：

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

不使用 Qt 构建 portable core：

```sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
```

## 信号路径

`Seed + Profile + Parameters → Generator → C11 DSP / C++20 Core → PCM16 WAV + Pack Manifest`

渲染完全离线。桌面界面负责配置和检查工作流，不会把 VentuSample 变成实时音频 host。音频链路不会进行后台录音、网络遥测或隐式原生库加载。

## 常见问题

**VentuSample 是 DAW 或 VST/AU host 吗？** 不是。它离线生成、编辑和处理音频。

**能复现一次渲染吗？** 生成器使用显式 seed 和参数，相同定义输入可重现相应素材。

**Genre validation 会自动识别音乐流派吗？** 不会。Genre contract 只对声明的约束评分，并支持 advisory 或 opt-in strict 检查。

**可以使用第三方采样吗？** 你需要自行确认每个导入源素材的使用权。参阅[来源集成与许可](docs/SOURCE_INTEGRATION.md)。

## 文档与贡献

查看[功能矩阵](docs/FEATURES.md)、[Sound Truth Duties](docs/SOUND_TRUTH_DUTIES_V1.md)、[hip-hop preset crate](examples/hip-hop-presets/README.md)、[Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md)、[MIDI 与重采样](docs/MIDI_AND_RESAMPLING.md)及[文档索引](docs/README.md)。

修改 engine 或 pack 格式前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。VentuSample 使用 [Apache-2.0 License](LICENSE)。

**创作契约：** 输入可复现、处理有边界、格式明确、离线渲染。
