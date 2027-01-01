<!-- VentuSample README · 简体中文 · top-tier repository identity v1 -->
<!-- VentuSample / editorial README identity 2027 -->
<div align="center">
<img src="docs/brand/readme-cover-2027.svg" alt="VentuSample editorial identity cover" width="100%" />
<h1>VentuSample — Hip-Hop 节拍与采样包生成器</h1>
<p><strong>制作完整节拍，构建风格统一的采样包，让每次渲染都可复现。</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>
</div>

## 项目概览

VentuSample 是一款本地优先的桌面制作工具，主要生成完整 Hip-Hop 节拍与结构化采样包。音乐配置、BPM、调性、律动、音色特征及显式 seed 决定可重复的生成结果。源音频保留在本地，不会在未提示的情况下被覆盖或上传。

## 制作能力

- 根据风格配置、速度、调性、律动、音色特征和 seed 生成完整节拍循环。
- 创建命名和元数据一致的 one-shot 采样及可复用源素材。
- 在打印选定版本前试听并比较确定性变化。
- 导出 WAV、受支持工作流中的 MIDI，以及包含生成参数的版本化采样包清单。
- 在节拍与采样包工作流中支持编曲、切片、声音设计、DSP、分析、母带处理与播放。
- 桌面工作站与文档化游戏音频接口共用原生引擎。

## 创作流程

```text
选择创作方向 → 设置配置、BPM、调性与律动 → 生成变化版本 → 试听和调整 → 导出音频、受支持的 MIDI 与清单。
```

## 快速开始

构建引擎需要 CMake 和支持 C++20/C11 的原生工具链。安装兼容的 Qt 6 后才会启用 Qt 6 桌面目标。原生核心不依赖可选 .NET 组件。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON\ncmake --build build --parallel\nctest --test-dir build --output-on-failure
```

## 环境要求

The Qt desktop target is enabled only when a compatible Qt 6 installation is available. Optional .NET components are not required by the native core.

## 产品边界

生成过程在本地执行并由参数驱动。WAV 是主要音频交付格式；MIDI 导出取决于具体工作流。Qt 6 桌面目标为可选项，需兼容的 Qt 6 安装。原生核心无需可选 .NET 组件即可构建。

## 架构职责

Reaper 负责创作意图、确定性编排与应用工作流。原生引擎负责 DSP 和有实时期限要求的音频处理。音频专属功能集中在 VentuSample。

## 文档

- [Ventu DAW Studio](docs/VENTU_DAW_STUDIO_V1.md)
- [Product system](docs/PRODUCT_SYSTEM.md)
- [Feature matrix](docs/FEATURES.md)
- [Beat and sample-pack direction](docs/PRODUCT_DIRECTION_PACKS_BEATS_V1.md)
- [Game-audio runtime contract](docs/GAME_AUDIO_RUNTIME_V1.md)
- [Contributing](docs/CONTRIBUTING.md)
- [License](LICENSE)

## 构建与测试

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## 参与贡献与许可

Contributions should follow [CONTRIBUTING.md](docs/CONTRIBUTING.md). Licensing terms are in [LICENSE](LICENSE).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). Beat and sample generation remains local, parameterized and auditable.</sub>

## 视觉识别与证据

封面属于品牌编辑视觉，并非应用截图。波形或流程图仅作为概念或技术示意。真实产品画面必须从可运行的桌面构建版本中采集，并记录准确提交、构建配置、音频后端和采集环境；生成图像不会被标注为已渲染的节拍或运行中的 DAW 屏幕。

---

> 声有其源，节奏有其序。
