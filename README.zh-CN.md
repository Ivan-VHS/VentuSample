# VentuSample — 离线音频采样生成器与 DSP 工作站

VentuSample 根据明确的 seed、风格配置和有界参数生成可重复的音频素材。可移植引擎结合 C11 DSP 层与 C++20 音频核心，用于生成、切片、重采样、离线效果处理和 PCM16 WAV 导出。Qt 6 desktop 是可选界面，并不是 real-time DAW 或 plugin host。

## 从灵感到成品采样

- 使用 seed、风格配置和参数生成确定性音频。
- 导入受限的 mono/stereo PCM16 WAV，放置 slices 并按半音重采样。
- 组合 loops、melody、drums 和 bass，并使用统一 timing、swing 与受控变化。
- 通过 offline DSP graph 路由音频，并限制 wet/feedback 和峰值。
- 导出 PCM16 WAV 与带来源及渲染元数据的版本化 pack manifests。
- 生成过程在本地离线执行；没有隐藏音频捕获或后台网络服务。

## 可预测的信号路径

    Seed + profile + parameters
              │
              ▼
    Deterministic generator
              │
              ▼
    C11 DSP layer → C++20 audio core
              │
              ├─ offline effects and analysis
              ▼
    PCM16 WAV assets + versioned pack manifest

VentuSample 不是 real-time DAW、VST/AU host、cloud service 或硬件 audio driver。相同的受支持输入和 seed 可在实现及文件格式范围内复现结果。

## 构建工作站

**要求：** CMake 3.21+、C11 编译器、C++20 编译器和 Git。Qt 6 Widgets 是可选 desktop 依赖。

构建不依赖 Qt 的可移植核心并运行测试：

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

可选 Qt 6 desktop 配置：

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

2026-12-08 最近一次 mainline 检查中 CI 失败，而 Quality, Repeatability and Native Contract 通过。Windows desktop build 在 src/mainwindow.cpp 报告了 C++ 编译错误，因此 portable core 与 desktop UI 必须分别验证。实时状态见上方 badges。

## 探索音频引擎

- [功能矩阵](docs/FEATURES.md) · [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md)
- [Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md) · [Hip-hop preset crate](examples/hip-hop-presets/README.md)
- [架构](docs/ARCHITECTURE.md) · [DSP 与 resampling](docs/MIDI_AND_RESAMPLING.md)
- [工程治理](docs/ENGINEERING_GOVERNANCE_V1.md) · [文档索引](docs/README.md)

## 创作准则

确定性输入。受限处理。明确文件格式。离线渲染。没有隐藏捕获、隐式设备控制或后台网络行为。

修改引擎、DSP 或 pack formats 前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。VentuSample 使用 [Apache-2.0](LICENSE) 许可证。