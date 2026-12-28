# VentuSample

<p align="center"><strong>确定性采样生成与多轨音频制作。</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md)</p>

<p align="center"><img src="docs/uiux/concept-board.svg" alt="VentuSample visual concept board" width="100%"></p>
<p align="center"><sub>产品概念预览；当前能力和成熟度见下文。</sub></p>

[Project Atlas](https://cdn.jsdelivr.net/gh/Ivan-VHS/VentuSample@main/PROJECT_ATLAS.html) · [Manifest](project-atlas/atlas.json) · [Atlas builder](tools/project_atlas.py)

## 项目概览

VentuSample 将程序化采样生成器与多轨音频工作站结合起来。核心目标是可重复的离线音频创作：生成参数和随机种子可以记录，音频片段可以编排到轨道和总线中，受支持的渲染路径可输出 PCM16 WAV。音频制作和 DSP 的职责由 VentuSample 自身承担，而不是分散到无关的平台仓库中。

## 核心能力

- 通过范围受限的参数和已记录的随机种子生成采样素材。
- 编排 WAV 片段、备用 take、轨道、总线和发送路由。
- 通过离线渲染路径混音并导出 PCM16 WAV。
- 查看音频电平并管理受支持的输入/输出设备。
- 使用独立于 Qt 桌面工作站的可移植核心构建配置。

## 可复现的制作会话

从已知采样预设或明确的参数集合开始。保存随机种子和来源引用，以便重新生成结果。导入或创建 WAV 素材，编排片段与备用 take，通过总线和发送路由轨道，并在导出前检查电平。将导出文件、会话描述和分析报告视为独立产物。只有在采样率、声道布局、位深、渲染设置和源素材明确时，才比较不同渲染结果。

建议流程：生成或导入 → 检查 → 编排 → 路由 → 混音 → 渲染 → 验证。最终交付时应保留会话配置和源素材副本，同时遵守素材许可证。

## 架构

可移植 CMake 配置可在不依赖桌面工作站的情况下构建核心。Qt Workstation 是独立的桌面配置，应单独验证。可选 VST3 hosting 依赖官方 Steinberg SDK 及其许可/安装条件。离线渲染负责文档所述的 PCM16 WAV 导出路径；可选设备和插件托管取决于主机系统，不能仅凭核心构建成功推断可用。

可移植 release 配置是验证核心功能的推荐基线。Qt 工作站是独立的产品界面，应在安装所需桌面依赖后单独构建和测试。可选插件支持必须针对确切的 SDK 版本和主机配置进行验证。

## 构建可移植核心

~~~sh
cmake --preset portable-release
cmake --build --preset portable-release --parallel 2
ctest --preset portable-release
~~~

可移植配置无需 Qt 桌面工作站即可构建核心，适合作为 CI 和贡献者的基础环境。

## 验证与交付

可重复的音频结果不能只记录项目名称：应保存生成种子、参数值、源文件、采样率、声道数、渲染格式和软件版本。避免削波，并实际检查导出的音频文件，而不是只依赖混音器的视觉状态。将原始素材与渲染交付物分开保存。比较渲染结果时，应使用相同输入和设置，或解释所有差异。

- 确认生成文件存在，并检查时长、声道、采样率和编码。
- 请实际试听渲染结果；仅凭可视电平表无法验证音质。
- 交付时保留项目修订版本、预设/随机种子和源素材来源。

## 成熟度与限制

核心可移植构建并不证明 Qt 桌面应用已针对所有平台完成打包。可选 VST3 hosting 需要官方 Steinberg SDK。设备枚举、实时音频行为和延迟取决于操作系统、驱动、音频接口、采样率和缓冲区设置。离线渲染成功不代表已测试实时硬件会话。

不要根据离线渲染成功推断实时设备支持、低延迟、通用插件兼容性或硬件加速。这些能力必须在目标系统和音频接口上单独测试。

## 工程实践与贡献

保持音频功能与平台集成之间的职责边界。为确定性生成、文件处理、路由和渲染边界添加测试。说明支持的格式和设备行为，不要宣称兼容所有驱动。不要提交受版权保护的采样包、私人录音、包含敏感路径的用户预设、构建目录或未授权 SDK 内容。PR 应包含可复现的会话或 fixture，以及实际运行的验证命令。

问题报告应包含最小可复现项目、相关媒体属性、操作系统、设备/驱动信息以及确切的构建或渲染命令。未经许可不得公开私人录音或第三方内容。

## 文档导航

[架构与文档](docs/) · [视觉识别图谱](docs/visual-atlas/IDENTITY.md) · [Reaper media-pipeline 集成](reaper-ops/media_pipeline.rpr) · [集成契约](reaper-ops/README.md) · [发行版本](https://github.com/Ivan-VHS/VentuSample/releases) · [许可证](LICENSE) · [许可与协作](LICENSING_AND_COLLABORATION.md)

---

<p align="center"><sub>VentuSample · Deterministic sample generation · Multitrack production · Four languages</sub></p>
