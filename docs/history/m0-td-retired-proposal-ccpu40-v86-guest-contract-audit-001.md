# CCPU40 与 V86 guest 契约一致性审计

> Archived planning record (2026-12-03): Historical planning; not currently queued or active.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## 所有者范围修订

进一步约束：原始 guest 缺陷保留；原始 MVDM/OpenNT host 缺陷只有
SoftPC 已有对应修复时才采用，否则登记 TODO 暂不修；项目新增代码／
适配缺陷则设计并验证修复。以原因而非文件位置分类，镜像里的项目
新增 hook 不能作为原版缺陷豁免。

2026-10-04 所有者要求基于已有审计更新结论，关闭首阶段，并在后续
阶段补齐所需非 WOW 缺口；已知 WOW 缺口交给既有 WOW32 候选包。
这取代下文最初的“全包仅审计、不实施修复”安排。有限范围、原始
owner 优先、guest 不可修改、不能把静态接线当运行等价等原则不变。
实际多阶段计划和唯一 handoff 见
[非 WOW 契约补齐计划](../etc/operations/t430-non-wow-contract-plan.md)；
准入仍仅以 CURRENT 为准。下文原始四阶段设计保留作为被取代的背景，
不再作为后续活动阶段的执行队列。

## 候选包

依照 2026-09-28 的所有者要求，本候选包排在
[NtvdmSystemRoot 与应用搜索隔离](m0-td-retired-proposal-ntvdm-system-root-path-isolation-001.md)
之后、各 WOW32 候选包之前，在当前已准入任务收口后按队列治理准入，
不打断当前任务。它不是新的 host
实现、WOW16 修复或 guest 介质修改；它产出一份可关闭的、以原始
OpenNT V86 monitor 语义为基准的 CCPU40 host/guest 契约账本。其目的
是判定当前 Win32/x86 CCPU40 worker 是否向原始 DOS、DOSX/DPMI 与
WOW16 guest 提供了它们实际依赖的服务形状，并将 `WRITE.EXE` 无法
启动的已证实边界交给唯一的原始 owner 包恢复；历史症状不预设为
当前构建必然存在的故障。

## 有限范围与证据复用

继承既有 T420、T422 的契约、源码与运行账本，以及准入时已完成的
图形呈现证据；WOW 证据入口见
[后续 WOW32 提案](m0-td-retired-proposal-wow32-production-completion-002.md#inherited-research-code-and-evidence)。
S1 冻结选定边界、源/构建/介质身份和待证项清单。已有结论只在输入
变化或出现反证时重开；不得重新进行全仓 BFS、完整 CPU 指令正确性
证明或重复已经关闭的全局源码研究。新增审计项必须说明其与选定
guest 契约的直接关联，不能无限扩张范围。

每个缺口沿用稳定 ID，交付原始 owner、当前 provider、证据、最小修复
范围及可执行验收条件。WOW 缺口通过[共享迁移表](m0-td-retired-proposal-wow32-production-completion-002.md#complete-proposed-s-sequence-and-transfer)
落实到唯一的 WOW32 候选 T 及其本地 S checklist，
非 WOW 缺口指定实际接收包；不另建无主的泛化审计队列。证据不足项
保持未完成并指定下一步有限取证，不能包装成等价或成功收口。

## 问题与判据

原始 guest 并不依赖“内核代码必须在场”，而依赖原 V86 monitor
呈现的可观察契约。CCPU40 取代了原 CPU30/内核 VDM monitor 的部分
执行角色，故必须逐项证明以下关系，而不能以 `COMMAND`、`MEM` 或
`EDIT` 的单项成功推断 WOW/DPMI 已等价：

```text
guest 发起点
  -> 原始 OpenNT V86/VDM owner
  -> 当前正式 x86 构建中的 CCPU40 / MVDM / adapter provider
  -> 返回、失败与清理语义
  -> 运行证据或明确的未达边界
```

审计范围为已选入产品的原始 DOS、`dpmi`/DOSX、`dpmi32`、`wow32` 与
其可达 CCPU40/SoftPC host 边界：BOP、特权指令/端口 I/O、异常与中断
反射、real/V86/protected-mode 转换、descriptor/table register、guest
memory/A20/EMS/XMS/DIB、异步事件以及 worker 退出清理。它不把 CPU30
重新引入产品，也不将 CSRSS、内核 VDM、Win32k 或 USER/GDI server
递归导入 standalone worker。

## 顺序与 S 切分

| S | 范围 | 退出条件 |
| --- | --- | --- |
| S1 | 冻结实际 x86 构建图与原始 V86 contract 面。枚举所有可达 BOP、模式转换、fault/interrupt、I/O、memory 与 lifecycle 边界，并为每项登记原始 guest caller、原始 owner、当前 provider、结构/寄存器 ABI 与 source/profile disposition。 | 账本双向闭合：每个 reached guest edge 有当前接收方；每个 reached CCPU40/adapter handler 有 guest 可达性或明确 profile 排除。 |
| S2 | 对 S1 的可疑或有限 binding 项逐项做原始源代码与当前路径对照；设计最小、默认关闭的边界 trace，验证 IP 推进、栈/寄存器、失败码、descriptor/table 与内存 lease 生命周期，不向指令执行循环增加常驻日志。 | 每项归为已等价、有限且有证据的适配、缺失/不等价，或不可达；没有“凭运行成功推断”的未分类项。 |
| S3 | 在不改变 guest 介质和功能语义的前提下，核对 `COMMAND`、`MEM`、`EDIT`、DOSX/DPMI 及 WRITE/WINMINE/SOL 当前最深运行基线；只对缺证或变化的契约补充定向取证。 | 每个工作负载保留精确产物和观察；可复现失败的首个确定阻断点归到具体 owner/interface，历史故障消失则记录消失，不强行推定 CCPU 或 guest 有错。 |
| S4 | 复核账本与实现差异：找出由当前 CCPU40/adapter 自主实现、空桩、默认值或重复策略造成的疑点；为每一项指定唯一后续 owner、原始恢复梯级、最小修复边界与回归矩阵。 | 无无主缺口；可立即恢复的原始代码与必须保留的有限 adapter 明确分开；不在本审计包内实施跨包修复。 |

## 交付物与验收

- 一份索引化证据账本，含每条契约的输入、原始 caller/owner、当前
  provider、ABI、调用/返回与清理、静态/运行证据、置信度与后续 owner。
- 一份当前镜像 diff、adapter 与自主实现的分离清单；仅列出实际改变
  契约的项，格式差异不计为语义风险。
- 最小 trace 的开关、位置和撤除条件设计；若为验证不得不加入代码，
  它必须默认关闭、位于既有边界 owner，且在该 S 结束时移除或转为
  已登记的测试工具，不能进入镜像逻辑。
- 固定 x86 build、直接与交互式 `COMMAND`/`MEM`/`EDIT` 回归，以及
  DOSX/DPMI 和 WRITE/WINMINE/SOL 的真实运行观测。未能自动化的 Console
  观察明确标为限制，不能伪称通过。

本包关闭时只声称“契约已审计并有唯一修复归属”，不声称 `WRITE.EXE`
已运行成功。若账本证明当前失败直接由一个已选 package 的漏接边界
造成，依赖优先规则将该完整 owner 包提升到后续队首；不得在 trace
观察中临时重写 CCPU、DOSX 或 WOW 策略。

## 非目标与停止条件

不改变 guest 二进制、不引入 CPU30、kernel VDM、CSRSS/CSR transport 或
私人 GUI 替代层；不以 NTVDMx64 补丁批量替换源代码。发现需要新 guest
介质、内核专有状态、跨包行为修复、既有 `COMMAND`/`MEM`/`EDIT`
回归时，停止相关验证并将结果记录为明确 handoff，不把修复扩大到
本审计包。当前活动包未收口时不提前实施本候选包。
