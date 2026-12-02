
<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="assets/readme/hero-banner-dark.svg"><source media="(prefers-color-scheme: light)" srcset="assets/readme/hero-banner-light.svg"><img src="assets/readme/hero-banner-light.svg" alt="VentuSample 程序化采样工作站" width="880"></picture></p>
<h1 align="center">VentuSample — 程序化采样工作站</h1>
<p align="center"><strong>离线 C++20 工作站，用于确定性采样生成、经过验证的 WAV 导入、创意 DSP 处理和 PCM16 导出。</strong></p>
<p align="center"><a href="https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml"><img alt="CI" src="https://img.shields.io/github/actions/workflow/status/Ivan-VHS/VentuSample/ci.yml?branch=main&style=flat-square&label=CI"></a> <a href="LICENSE"><img alt="Apache-2.0" src="https://img.shields.io/github/license/Ivan-VHS/VentuSample?style=flat-square"></a></p>

[快速开始](#快速开始) · [Revival 更新](#文档-revival-更新) · [视觉概览](#视觉概览) · [架构](#架构) · [文档索引](docs/README.md)

> **产品边界：**VentuSample 离线生成和处理音频。它不是实时音频引擎、DAW、VST/AU host 或云服务。可选 Qt 6 桌面外壳与可移植 DSP/core 构建分离。发现 plugin manifest 并不意味着加载代码。

## 相关操作系统产品：DuckOS

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<p align="center"><img src="assets/readme/dashboard.svg" alt="VentuSample 项目概览" width="100%"></p>

[源代码仓库](https://github.com/Ivan-VHS/VentuSample) · [CI 工作流](.github/workflows/ci.yml) · [文档索引](docs/README.md) · [Apache-2.0](LICENSE)

## 桌面应用实际截屏

<p align="center"><a href="assets/screenshots/ventusample-studio.png"><img src="assets/screenshots/ventusample-studio.png" alt="VentuSample 在 Windows 上运行的实际截屏" width="100%"></a></p>
<p align="center"><sub>1920×1080 · 点击图片可打开原始 PNG 文件。</sub></p>

这是 VentuSample 在 Windows CI 桌面上运行时的真实截图，来自构建后的 Qt 应用。横幅和数据流图是另外制作的原创 SVG 矢量插图。

### 架构一览

<p align="center"><img src="assets/readme/workflow.svg" alt="VentuSample implemented data flow" width="100%"></p>

实际流程：参数与 seed → C++20 渲染器 → 立体声缓冲区 → 可选离线 DSP → PCM16 WAV 与 JSON manifest。


[![C++20 CI](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/VentuSample/ci.yml?branch=main&label=C%2B%2B20%20CI)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml)  [![Qt desktop jobs](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/VentuSample/ci.yml?branch=main&label=Qt%20desktop%20jobs)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml)  [![License](https://img.shields.io/github/license/Ivan-VHS/VentuSample)](LICENSE)


> **项目范围：** VentuSample 是一款基于 C++20 的原生工作站，用于确定性程序化生成采样包并离线处理 WAV。安装 Qt 时可使用 Qt 6 桌面界面，也可以单独构建可移植的 DSP/核心库。它不是托管 Web Demo、浏览器 Sandbox、DAW、音频设备主机或生产音频服务。文档已于 **2026-11-22** 对照 `main` 分支核对。

## 项目用途与边界

VentuSample 根据明确的参数和 seed 在本地创建嘻哈采样包。它可以渲染音频、通过离线 DSP 处理受支持的 WAV 文件，并生成描述设置和输出的版本化 JSON manifest。无需 DAW、音频接口、网络连接或托管后端。

目标用户包括 Beatmaker、声音设计师、音频开发者、QA 工程师和需要确定性、可检查采样生成及可重复离线处理的审查者。

### 已实现的功能

| 模块 | 已实现行为 | 明确边界 |
|---|---|---|
| 程序化生成器 | Full Loop、Melody、Drums、Bass 和 One-Shot Kit 输出 | 本地渲染；相同 seed/设置会生成相同结果 |
| 音频导出 | 立体声 PCM16 WAV 和版本化 JSON manifest | 本地文件；不会覆盖已有输出文件 |
| WAV 导入 | 受支持的 PCM16 mono/stereo 源文件 | 验证大小、帧数、采样率和格式 |
| Quantum Audio Engine | 133 个类型化模块 ID 和 21 个可复用 DSP 内核 | 创意离线 DSP，不是物理量子计算 |
| Migrated C11 processing | 有界 WAV I/O、滤波器、压缩器、饱和处理、限幅器和测量 | 独立 C11 构建目标，离线缓冲区 |
| Offline spectrum analysis | 对现有缓冲区计算 FFT 峰值、谱质心和 85% rolloff | 有界 256–65,536 点 FFT；不访问音频设备 |
| 采样率转换 | 对单声道/立体声缓冲区进行有界线性插值 | 预览级质量；不包含抗混叠滤波 |
| MIDI 文件检查 | 解析 Standard MIDI File 格式 0/1、音符、速度和拍号 | 有界只读解析；不访问 MIDI 设备或播放 |
| Stochastic Router | 可选的 seeded 路由，使用八个内置处理器 | 离线缓冲区处理；默认关闭 |
| Plugin Manager | 19 个内置工具和经过审查的 C++20 handler API | manifest 发现仅读取元数据；不任意加载 DLL/SO |
| Atomic-Quantum 133 | 独立的有界经典模拟子集 | 不访问量子硬件 |
| Reaper Bridge | 构建时可选的 C17 integer-expression ABI | 显式本地源码路径；不进入音频 DSP 路径 |

生成器包含 14 种配置：Boom Bap、Billionaire Golden Era、East Coast、Harlem Dip-Trap、G-Unit、Modern Trap、Atlanta Trap、UK Drill、UK Grime、Memphis、Jazz Rap、G-Funk、Boom Trap 和 Cripple Trill。

该应用不是实时音频引擎。渲染和 DSP 在工作线程中离线执行；没有音频设备回调、播放热切换、VST/AU 主机、任意第三方插件加载器或 DAW 自动化。

下方 Windows 图片是桌面应用截屏，不是浏览器预览。


## Reaper 集成

## 插件执行策略

原生插件主机现在会验证生成参数、应用输出包大小预算，并记录执行关联 ID 和运行状态指标。请参阅[插件执行策略](docs/PLUGIN_EXECUTION_POLICY.md)。Soft deadline 在处理器返回后观测，不会强制终止执行。

VentuSample 可使用版本化的 Reaper C17 ABI 执行确定性的控制表达式和 selfhood 查询。Reaper 不进入实时 DSP 路径；生成、缓冲区、路由及离线处理仍由原生 C++20 负责。

详见 [Reaper 集成说明](docs/REAPER_RUNTIME_INTEGRATION.md)。

## 快速开始

**环境要求：**CMake 3.21+、C++20 编译器（GCC、Clang 或 MSVC）和 Git。桌面应用需要 Qt 6 Widgets；核心可在没有 Qt 时构建。Ninja 可选。

Linux 桌面构建（CI 使用 Ubuntu 24.04 软件包）：

~~~sh
sudo apt-get update
sudo apt-get install -y cmake ninja-build g++ qt6-base-dev
git clone https://github.com/Ivan-VHS/VentuSample.git
cd VentuSample
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
./build/VentuSample
~~~

不使用 Qt 构建可移植核心：

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

Windows 使用 MSVC 和 Qt 6：

~~~sh
cmake -S . -B build -A x64 -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
~~~

## 文档 Revival 更新

| 之前 | Revival 文档 |
|---|---|
| 单一静态 Hero | 浅色/深色主题配对 SVG，并提供可访问回退 |
| 生成器、DSP 和桌面 UI 混合描述 | 明确离线渲染流程和产品边界 |
| 截屏与流程图未明确区分 | 真实 Studio 截屏与单独标注的数据流程图 |
| 构建方式隐藏在长说明中 | 分别说明 Linux 桌面、Windows 桌面和无 Qt 核心构建 |
| 功能状态分散在详细页面 | 摘要链接到 DSP、插件与架构契约 |

这是文档更新，**不代表软件版本升级或新 Release**。渲染行为与成熟度以代码、测试、manifest 和 schema 为准。

## 已实现范围

| 领域 | 当前行为 | 边界 |
|---|---|---|
| 程序化生成器 | Loop、Melody、Drums、Bass、One-Shot Kit；14 种 profile | 固定 seed 和设置时可复现 |
| 音频 I/O | PCM16 WAV 导入/导出和版本化 JSON manifest | 经过验证的本地文件，无云同步 |
| 离线 DSP | 滤波、饱和、立体声联动压缩、限制器和测量 | 离线缓冲区，无音频设备回调 |
| Quantum Audio Engine | 类型化模块目录与可复用处理 kernel | 创意 DSP 分类，不是物理量子计算 |
| Stochastic Router | 可选 seeded 内置处理器路由 | 离线处理，默认关闭 |
| Plugin Manager | 内置工具和经过审查的 C++ handler API | 元数据发现不会加载任意 DLL/SO |
| MIDI / 分析 | 有界 MIDI 检查和离线 FFT 测量 | 无 MIDI 设备或播放路径 |
| Reaper bridge | 可选 C17 整数表达式 ABI | 显式本地源码路径，不属于 DSP 引擎 |

## 视觉概览

<table><tr><td width="50%"><a href="assets/screenshots/ventusample-studio.png"><img src="assets/screenshots/ventusample-studio.png" alt="VentuSample 桌面工作站实际截屏" width="100%"></a><p><sub><strong>真实桌面截屏</strong> — 正在运行的应用程序，并非模型图。</sub></p></td><td width="50%"><img src="assets/readme/workflow.svg" alt="VentuSample 参数、生成器、音频缓冲区、离线 DSP 和 WAV 导出流程图" width="100%"><p><sub><strong>架构示意图</strong> — 音频数据流程，并非 UI 截图。</sub></p></td></tr></table>

## 架构

~~~mermaid
flowchart LR
  A[参数 + seed] --> B[C++20 generator]
  B --> C[Stereo float buffer]
  C --> D[可选离线 DSP / routing]
  D --> E[PCM16 WAV]
  D --> F[版本化 JSON manifest]
  G[Qt 6 desktop shell] --> A
  H[已验证 WAV 输入] --> D
  I[Native tests] --> B
~~~

## 配置与信任

项目不需要根目录 .env、账户、API Token 或网络连接。实际 CMake 选项：

| 选项 | 默认值 | 用途 |
|---|---:|---|
| VENTU_BUILD_DESKTOP | ON | Qt 6 Widgets 可用时构建桌面目标 |
| VENTU_BUILD_TESTS | ON | 构建原生测试 |
| VENTU_ENABLE_SANITIZERS | OFF | 在受支持 GCC/Clang 中启用 ASan/UBSan |
| REAPER_SOURCE_DIR | 空 | 可选表达式 bridge 的显式本地 Reaper checkout |

插件 manifest 仅作为元数据发现。只有附加经过审查的原生 C++ handler 后插件才会启用；不会加载任意 entrypoint 或 DLL/SO。

## 仓库结构

| 路径 | 职责 |
|---|---|
| src/ | C++20 生成器、渲染器、DSP kernel、插件管理器、Qt UI 和可选 bridge |
| src/compat/pytyliki-dsp/ | 迁移的 C11 缓冲区处理库 |
| integrations/cockos-reaper/ | 可选 REAPER Lua helper actions |
| tests/ | 原生 DSP、生成器、manifest、UI 和回归测试 |
| schemas/ | 版本化 preset、plugin 和 report 契约 |
| docs/ | 音频流程、插件、预设、架构和 UI 契约 |
| assets/readme/ | 主题适配 Hero 和流程示意图 |
| assets/screenshots/ | 桌面 UI 实际截屏 |
| .github/workflows/ | Native CI 和项目质量检查 |

## 验证与当前状态

~~~sh
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
git diff --check
~~~

参见 [架构](docs/ARCHITECTURE.md)、[功能矩阵](docs/FEATURES.md)、[Plugin Manager](docs/PLUGINS.md)、[MIDI 与重采样](docs/MIDI_AND_RESAMPLING.md) 和 [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md)。CI 截图属于 workflow artifact；测试通过不代表已部署 Web 服务或发布 Windows 安装包。

## 参与开发

请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)、[README Visual Standard](docs/README_VISUAL_STANDARD.md) 和 [SECURITY.md](SECURITY.md)。DSP、文件限制、manifest 或 plugin lifecycle 的修改需要针对性的原生测试。

## 许可证

[Apache-2.0](LICENSE)。
