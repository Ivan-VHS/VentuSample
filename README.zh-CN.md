# VentuSample：原生音乐与采样工作站

**确定性采样创作与多轨音频制作。**
[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · **简体中文**

## 功能

- 基于 Qt 6 Widgets 的原生桌面界面。
- 使用 C++20 和 C11 实现的程序化生成、采样处理和离线 DSP 核心。
- 面向 14 种嘻哈及相邻风格配置的可复现立体声节奏模式。
- 导入 PCM16、PCM24 和 IEEE Float32 WAV，可将每小节切分为 4/8/16/32 段并按半音移调。
- 导出带有 peak 和 RMS 元数据的 PCM16 WAV。
- 以 `.ventu` 格式保存和重新打开 DAW 会话，嵌入音频并保留轨道、分轨、路由、Comp 区域和自动化。当前版本遇到仍插入的原生插件时会拒绝保存，避免静默丢失插件状态。
- 采样包清单、受限资源检查和确定性元数据对比。
- 如果安装了 .NET 10 SDK，可选用本地 C# 音乐引擎进行编曲和整曲渲染。

## 技术与环境要求

- CMake 3.21 或更高版本。
- C++20 和 C11 工具链。
- 原生桌面界面需要 Qt 6 Widgets。
- 可选的 C# 编曲与渲染引擎需要 .NET 10 SDK。

即使没有可选的 .NET SDK，也可以构建原生核心。仓库不包含神经网络权重；音乐引擎使用文档说明的程序化后端。

## 构建与测试

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

安装了兼容 Qt 6 后才会启用原生桌面目标。如果缺少可选的 .NET SDK，CMake 会报告跳过该音乐引擎。

## 项目边界

在这组项目中，VentuSample 负责音乐制作、采样生成、离线合成和音频渲染。其他应用可以使用导出的音频或经过审阅的采样包数据，而无需再嵌入另一套制作引擎。

## 预算规划器 v1

原生桌面应用在 **文件 → 预算规划器** 中提供本地预算规划工作区。该功能由可移植的 C++20 库实现，而不是仅在 UI 中进行计算。

- 六个可编辑支出类别，以及以乌克兰格里夫纳（UAH）计价的总限额。
- 七种预设分配方案。
- 实时计算计划支出、剩余金额和预算使用比例。
- 超出预算时会立即提示；无效方案不会覆盖当前计划。
- 独立的 CTest 覆盖计算和方案应用。

这是本地预算分配辅助工具，不是会计系统、银行集成或支付服务。

## 文档

- [项目契约](docs/UNIFIED_PROJECT_CONTRACT.md)
- [DAW 项目格式 v1](docs/DAW_PROJECT_FORMAT_V1.md)
- [Reaper 操作策略](reaper-ops/project_store.rpr)
- [节奏与渲染一致性](docs/QUALITY_MONOLITH_RHYTHM.md)
- [嘻哈预设示例](examples/hip-hop-presets/README.md)
- [快速入门](GETTING_STARTED.md)

## 参与和许可证

请参阅 [CONTRIBUTING.md](CONTRIBUTING.md)、[SECURITY.md](SECURITY.md) 和 [LICENSE](LICENSE)。
