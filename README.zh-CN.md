# VentuSample — 原生嘻哈采样生成器与音频工作站

> 用于程序化采样创作、节拍制作、多轨录音、混音和离线渲染的桌面音乐制作环境。

[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · **简体中文**

<p align="center"><img src="docs/uiux/concept-board.svg" alt="VentuSample music workstation concept board" width="100%"></p>
<p align="center"><sub>Visual concept reference — see the feature and implementation notes below for current status.</sub></p>

VentuSample 将可复现的采样生成器与持续完善的原生 DAW 工作流整合在一起。可移植引擎包含 C11 DSP 组件和 C++20 多轨工程图；桌面应用基于 Qt 6。项目关注本地音乐制作、可重复生成、可检查的采样包元数据以及明确的音频设备选择。

## 音乐制作能力

- **程序化采样生成：** 基于 seed 生成可复现的立体声模式，覆盖 14 种嘻哈及相关风格配置。
- **采样工作流：** 导入受支持的 WAV 文件，选择每小节 4/8/16/32 个切片，并按半音进行移调重采样。
- **音频导出：** 输出带有 peak 和 RMS 元数据的 PCM16 WAV。
- **采样包完整性：** 版本化清单、有界资源检查和确定性元数据比较。
- **Ventu DAW v1：** 创建音轨和总线、编排音频片段、管理备用 take、从指定输入录音并通过指定输出播放。
- **混音与输出：** 调节 gain、pan、mute、solo、record-arm 和路由；通过离线母带处理链输出工程混音。
- **可选效果与编曲：** 配置官方 Steinberg SDK 后可启用原生 VST3 托管；安装 .NET 10 后，可选本地 C# 引擎支持编曲和完整歌曲渲染。

## 技术栈与要求

| 组件 | 要求 |
|---|---|
| 原生引擎 | C11 与 C++20 |
| 构建系统 | CMake 3.21+ |
| 桌面界面 | Qt 6 Widgets 与 Qt Multimedia |
| 可选编曲引擎 | .NET 10 SDK |
| 可选 VST3 托管 | 兼容的 Steinberg SDK 环境 |

项目不附带神经网络模型权重。文档中的音乐引擎使用程序化后端；构建原生核心不需要可选的 .NET 组件。

## 构建与测试

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

安装兼容 Qt 6 后会启用桌面目标。若未启用可选 .NET 引擎，CMake 会给出提示。

## 当前 DAW 的边界

VentuSample 是一个真实但有明确范围的 DAW 基础，并不声称已达到成熟音频工作站的功能完整度。当前桌面界面尚未提供完整的工程保存与崩溃恢复、撤销/重做、波形编辑、片段拖动/裁切/淡入淡出、MIDI 乐器、钢琴卷帘、自动化与发送编辑器、插件状态持久化、自动插件延迟补偿或经过认证的硬实时音频。

VST3 插件在进程内执行原生代码；只加载可信模块。音频输入和输出设备需要明确选择。

## 预算规划器 v1

原生桌面应用在 **文件 → 预算规划器** 中提供本地预算规划工作区。计算由可移植的 C++20 库执行。
- 六个可编辑支出类别，以及以乌克兰格里夫纳（UAH）计价的总限额。
- 七种预设分配方案。
- 实时计算计划支出、剩余金额和预算使用比例。
- 超出预算时会立即提示；无效方案不会覆盖当前计划。
- 独立的 CTest 覆盖计算和方案应用。

这是本地预算分配辅助工具，不是会计系统、银行集成或支付服务。

## 文档

- [架构与实现地图](ARCHITECTURE.md)
- [Repository Atlas 生成器](tools/repository_atlas.py)
- [视觉概念板](docs/uiux/concept-board.svg)
- [贡献指南](CONTRIBUTING.md) · [安全政策](SECURITY.md) · [许可证](LICENSE)

## 搜索关键词

嘻哈采样生成器 · 节拍制作软件 · 程序化鼓组模式 · 原生音频工作站 · 多轨录音 · WAV 采样切片 · 离线音频渲染 · C++20 DSP · Qt 6 DAW · VST3 音频效果
