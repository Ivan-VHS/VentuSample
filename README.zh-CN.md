# VentuSample — 嘻哈节拍与采样包生成器

**制作完整节拍。构建声音统一的采样包。让每次渲染都可复现。**

VentuSample 专注于两个核心任务：

1. **Beat Generator（节拍生成器）** — 根据风格配置、BPM、调性、律动、音色和 seed 创建完整嘻哈 loop。生成可复现的变化版本，试听并输出选定的节拍。
2. **Sample Pack Builder（采样包构建器）** — 生成有组织的 one-shot 采样集合和可复用素材，提供统一的声音特征、文件命名、WAV 导出和版本化 manifest。

应用中的其他功能都服务于这两个结果。编曲、切片、声音设计、DSP、分析、MIDI、母带处理和试听都是辅助工具，而不是彼此竞争的产品方向。

## 核心创作流程

```text
选择音乐方向
  → 设置风格、速度、调性和律动
  → 生成节拍或采样包变化版本
  → 试听并比较各版本
  → 调整 pocket、素材、音色和混音平衡
  → 导出 WAV、可选 MIDI sidecar 和采样包 manifest
```

共享的 C++20/C11 核心在本地渲染音频。明确的参数和 seed 保证结果可复现。Manifest 会记录实际设置和导出文件。用户源音频不会被静默覆盖，也不会被上传。

## 两个核心工作流

### Beat Generator

创建完整 loop，也可以专注于其中的音乐层：

- Full Loop、Melody、Drums 和 Bass 目标。
- 14 种程序化嘻哈及相邻风格配置。
- BPM、调性、音阶、小节数、swing、军鼓偏移、三连音和 micro-humanization。
- 通过 seed 生成变化版本，便于比较音乐方案。
- 离线纹理处理、滤波、饱和度、立体声和 bus processing。
- WAV 输出以及可选 MIDI sidecar。

### Sample Pack Builder

创建声音集合，而不只是单个文件：

- One-Shot Kit 多版本生成。
- 统一的 WAV 格式、文件名和采样包元数据。
- 素材检查、受限导入和采样质量检查。
- 对用户选定的素材执行 chop、pitch 和 resampling。
- Manifest 保存参数、seed 和素材来源信息。
- 防止覆盖已存在的导出目录。

采样包生成的首要改进方向是集合的一致性：声音覆盖实用、响度和音色统一、文件组织清晰、变化有意义、manifest 可信。

## 辅助工具

CRATE 提供共享的制作流程：素材选择、chops、pocket、鼓组、loops、纹理和输出。Sample Workbench、DSP、质量分析、MIDI、播放和编曲都用于提升这两个主要结果。

多轨 DAW 和可选插件托管是辅助工具，不决定默认首页、主导航或产品承诺。实现边界见 [Ventu DAW Studio v1](docs/VENTU_DAW_STUDIO_V1.md)。

面向应用、游戏和系统音效的 Creative Pack Foundry 是扩展工作流，不是主要的 Sample Pack Builder。

## 产品契约与实现

- [核心产品方向：节拍和采样包优先](docs/PRODUCT_DIRECTION_PACKS_BEATS_V1.md)
- [产品系统](PRODUCT_SYSTEM.md)
- [功能矩阵与实现边界](docs/FEATURES.md)
- [CRATE 制作流程](docs/CRATE_PRODUCTION_SUITE.md)
- [Pack v3 schema](schemas/ventusample.pack.v3.schema.json)
- [架构地图](PROJECT_ATLAS.md)

产品契约保存在 [product-core/product-direction.v1.json](product-core/product-direction.v1.json)，并由 `ventusample-product-direction` 测试验证。每项功能声明都必须与代码、schema、fixtures 和测试一致；仅有界面或文档不代表功能已经完成。

## 技术与环境要求

- CMake 3.21 或更高版本。
- C++20 和 C11 工具链。
- 原生桌面应用需要 Qt 6 Widgets。
- 可选的 .NET 10 SDK 用于额外的整曲编曲引擎。

仓库不包含神经网络权重。核心节拍和采样包生成使用本地程序化引擎；可选组件不应成为基础构建的前置条件。

## 构建与测试

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

即使没有可选的 .NET 组件，也可以构建原生核心。安装兼容的 Qt 6 后会启用桌面目标。

## 项目边界

VentuSample 是 Ivan-VHS 项目组中唯一的音频引擎所有者。其他应用可以使用导出的音频和经过验证的采样包元数据，但不应创建另一个竞争性的节拍与采样生成引擎。

## 参与和许可证

请参阅 [CONTRIBUTING.md](CONTRIBUTING.md)、[SECURITY.md](SECURITY.md) 和 [LICENSE](LICENSE)。
