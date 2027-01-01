<!-- VentuSample README · zh · project maintainer: Ivan-VHS -->
<div align="center">
<img src="assets/screenshots/ventusample-studio.png" alt="VentuSample 原生桌面工作室截图" width="100%" />
<img src="design-system/ventusample-wavefield.svg" alt="VentuSample 声音与节拍波形视觉图" width="48%" />

# VentuSample — 嘻哈节拍与采样包生成器

**生成完整节拍，构建风格统一的采样包，并确保每次渲染可复现。**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Engine-C%2B%2B20%20%7C%20C11-171717?style=for-the-badge" alt="C++20 and C11" />
<img src="https://img.shields.io/badge/Build-CMake-f0c94a?style=for-the-badge" alt="CMake" />
<img src="https://img.shields.io/badge/Workflow-Local%20%26%20reproducible-171717?style=for-the-badge" alt="Local reproducible workflow" />
<img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Four languages" />
</div>

## 项目简介

VentuSample 是一款本地优先的桌面音乐制作工具，聚焦两类成果：完整嘻哈节拍与结构化采样包。音乐风格配置、BPM、调性、律动、音色特征和显式随机种子共同驱动可复现生成；源音频保留在本地，不会被静默覆盖或上传。

## 主要创作流程

`选择方向 → 设置风格、BPM、调性与律动 → 生成变体 → 试听并精修 → 导出音频、适用时导出 MIDI 及清单。`

## 创作能力

- Beat Generator 根据风格配置、速度、调性、律动、音色特征和种子生成完整循环。
- Sample Pack Builder 创建分类清晰、命名一致并带有元数据的 one-shot 采样包与可复用素材。
- 在打印选定版本之前，试听并比较可复现的生成变体。
- 导出 WAV、适用时导出 MIDI，并生成包含生成参数的版本化采样包清单。
- 编曲、切片、声音设计、DSP、分析、母带处理和播放都服务于“节拍 + 采样包”主流程。
- 共享原生引擎同时支持桌面工作站与已文档化的游戏音频接口。

## 技术栈

| Area | Details |
|---|---|
| 原生引擎 | C++20 / C11 |
| 桌面界面 | 环境可用时使用原生 Qt 6 |
| 构建与测试 | CMake + CTest |
| 渲染 | 本地执行，由种子与参数控制 |
| 输出 | WAV、受支持时的 MIDI、版本化清单 |

## 构建与测试

构建原生引擎并运行测试套件。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The Qt desktop target is enabled when a compatible Qt 6 installation is available. The native core does not require optional .NET components.

## 产品边界

生成在本地执行并由参数驱动。原生核心无需可选 .NET 组件即可构建；只有检测到兼容的 Qt 6 安装时才启用 Qt 桌面目标。WAV 是主要音频交付格式，MIDI 导出取决于具体工作流。

## 文档

- [Ventu DAW Studio](docs/VENTU_DAW_STUDIO_V1.md)
- [产品系统](PRODUCT_SYSTEM.md)
- [功能矩阵](docs/FEATURES.md)
- [节拍与采样包产品方向](docs/PRODUCT_DIRECTION_PACKS_BEATS_V1.md)
- [游戏音频运行时契约](docs/GAME_AUDIO_RUNTIME_V1.md)
- [Contributing](CONTRIBUTING.md)
- [许可证](LICENSE)

## 项目维护者

[ Ivan-VHS ](https://github.com/Ivan-VHS)
