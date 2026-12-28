# VentuSample

<p align="center"><strong>确定性采样引擎 / 多轨工作站</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027</sub></p>

## 1. 🜏 本体契约

VentuSample 是确定性的音频制作工具：程序化采样生成、多轨编排、路由、混音和离线 PCM 交付共享一条可检查的会话路径。

## 2. ⚔️ 主权宣言

核心生成与离线渲染优先本地执行。可移植核心使用 CMake；Qt 工作站和可选 VST3 hosting 会增加平台/SDK 依赖。文档化离线渲染不需要云账户。这不代表所有实时音频设备均无依赖。

## 3. 🩸 血契规范

- 保留生成随机种子和素材来源。
- 将源素材、会话状态和渲染交付物分开。
- 避免削波并检查导出的 PCM 文件。
- VST3 hosting 仅在官方 SDK 条件满足时启用。
- 没有主机测试时，不宣称实时延迟或设备兼容性。

## 4. 🔮 Ω 阶段路线图

当前：确定性采样、多轨会话模型和离线 PCM16 WAV 渲染。下一阶段：更可靠的会话交换、渲染复现和可测量音频 QA。Ω：形成可移植制作核心，具备可验证 stems 和可重复 render manifest；实时设备仍需单独验证。

## 5. ⚙️ 自举链

可移植核心通过 CMake 构建；Qt Workstation 是独立配置。可选 VST3 需要官方 Steinberg SDK。这不是自编译 C89 自举流程。

~~~sh
cmake --preset portable-release
cmake --build --preset portable-release --parallel 2
ctest --preset portable-release
~~~

## 6. 🛡️ 威胁模型矩阵

| 威胁面 | 控制 / 响应 | 边界 |
|---|---|---|
| 削波 / 破坏性渲染 | 检查电平、渲染边界和导出文件。 | 混音器视觉状态不能证明实际听感。 |
| 生成不可复现 | 记录随机种子、参数、源文件、采样率、声道和软件修订。 | 输入素材或设置不同则不能直接比较。 |
| 未获许可的插件或媒体资源 | 保留 SDK/素材声明并核实再分发权利。 | VST3 hosting 受官方 SDK 条款约束。 |

## 7. 📐 一致性向量

运行可移植 CMake 构建和 CTest；检查 PCM16 WAV 元数据并实际试听。该命令序列是验证路径，不是实时音频的全面认证。

~~~sh
cmake --preset portable-release
cmake --build --preset portable-release --parallel 2
ctest --preset portable-release
~~~

这些命令定义验证路径，并非通用通过率承诺。请针对精确 commit 查看 CI。

## 8. 🗣️ 错误方言

保留操作、源路径、preset/seed、渲染设置和原生错误输出。本文不声称存在稳定公开的 DSP 数字错误注册表，不要虚构。

保留子系统、操作、输入上下文、原生错误详情和可执行恢复建议。仅在项目实际定义时使用稳定代码；不虚构错误注册表。

## 9. 🧬 ABI / 类型代数

音频/会话数据、WAV 媒体、路由状态和插件托管属于不同契约。文档化的离线导出为 PCM16 WAV。可选 VST3 hosting 取决于官方 Steinberg SDK，不代表保证兼容所有插件。

## 10. ⏳ 时间锚点

- **Anchor date:** 2026-12-28
- **Baseline commit:** `fa47d999135ee55dd77134e3bf98c076706c21ee`
- **Git tree object:** `fd8eb399464c7c22fedbe68098c855189a0dc5b9`
- **Digest semantics:** native Git object ID; not SHA-3 and not a release signature.

Commit 和 tree ID 标识本次 README 改版的精确基线快照。它们是原生 Git 对象 ID，不是虚构的 SHA-3 摘要，也不代表已签名发行版。

## 11. 🎭 美学原型

Dark Architect / Studio Hardware：石墨控制表面、克制的香槟/黄铜强调、对齐的电平表、触感式传输控制和完整音频画布。不使用虚假的模拟表或伪造设备状态。

## 12. 🔄 生态共生

VentuSample 向 DIND 制作流程提供 mastered WAV/stems。Noi 负责播放与审看，而非音频母带处理。Reaper 契约可描述交接元数据，但不能替代音频引擎。

## 13. 🪦 反模式墓园

不宣称零延迟。不宣称通用驱动支持。未经许可不再分发 Steinberg SDK。不把 source/session/render 混成不透明文件。不把母带职责交给 Noi。

## 14. 📜 许可证即契约

Apache License 2.0。保留 LICENSE 和第三方声明。Steinberg SDK、插件、采样包、录音及随包媒体遵循各自许可证。

## 15. ✍️ 作者签名

仓库所有者 / 维护者标识：`Ivan-VHS`。本文不声明个人 GPG 指纹。请通过 GitHub 元数据核验 commit 签名。

**Maintainer seal:** Ivan-VHS · VentuSample · Sovereign Edition 2027

---

<p align="center"><sub>Cold clarity. Explicit boundaries. Verifiable claims.</sub></p>
