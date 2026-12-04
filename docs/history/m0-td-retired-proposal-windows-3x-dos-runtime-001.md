# Proposal — Windows 3.x 非 WOW 路径可行性调研

> Archived planning record (2026-12-03): Historical planning; not currently queued or active.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## 候选包与所有者目标

所有者于 2026-10-03 要求在队尾调研不使用 WOW 那套运行 Windows 3.x
的可能性；2026-10-06 将原提案的 Windows 1.01 实施与验收移交
[新的队首候选包](m0-td-retired-proposal-windows-101-ega-inport-runtime-001.md)。本提案
现在只保留 Windows 3.x 非 WOW 可行性调研，是队尾的未编号候选 T，不改变当前
[活动任务](../states/CURRENT.md)，不提前实施或分配数字 T。

Windows 3.x 是有证据的可行性调研，不预先承诺全部版本或模式跑通。
准入时冻结对照环境、介质和操作，明确
可复现的行为；对照环境不可用则保留限制，不虚构等价结果。

## Windows 3.x 不经 WOW 的可行性调研

明确区分 3.0、3.1 与实际取得的其他 3.x 版本，以及它们各自存在的
real、standard、386 enhanced 执行模式。逐个核对真实支持条件，
不得推定每个版本都提供全部模式，或以一种模式的结果代表另一种。

这里的“非 WOW”指 Windows guest 自己的 kernel、USER/GDI、驱动和
应用在 NTVDM guest 内执行，不经 WOWEXEC/WOW32 将 Win16 调用转换为
宿主 GUI。原始 DOSX/DPMI 服务是否仍是某个模式所需的 DOS 边界，
必须单独确认；不能因为禁止 WOW 就盲目移除一切保护模式服务。

调研应产出逐版本/模式的可执行矩阵：

| 调研面 | 必须说明的事实 |
| --- | --- |
| 启动与 DOS 环境 | guest DOS 版本、配置、安装/驱动要求、启动链和实际最深到达点。 |
| CPU 与模式转换 | real/protected/V86 转换、异常、中断、descriptor、特权操作及选定 CCPU40 的实际可用边界。 |
| 内存与服务 | A20、XMS/EMS、DOSX/DPMI、VCPI 或其他实际依赖；哪些已经具备、哪些确实缺失。 |
| 设备与图形 | guest EGA/VGA 驱动、BIOS/端口/显存和键鼠路径；避免混淆 host WOW GUI 与 guest 显示。 |
| 386 enhanced 路径 | guest VMM/VxD 对机器和 DOS 的要求、与现有执行合同的冲突，以及是否能在当前源和架构内满足。不能预设可行或不可行。 |
| 修复归属 | 每个阻断点的唯一 owner、原始源依据、最小完整修复包、依赖、验证入口和架构限制。 |

利用合法取得的原始介质进行有界启动试验和定向观测；列出通过、
失败、未测试及缺少前提的情况。最终对各版本/模式分别给出：当前
可运行、存在明确可修复依赖、需要额外架构准入，或在现有约束下
不可行，并附证据。可行性结果不等于 Windows 3.x 实现交付；后续
实现按所有者决定单独准入，不静默扩大本候选包。

## 建议实施阶段

1. 冻结合法介质身份、配置、对照环境和实际构建；复用现有 CPU、
   DOS、内存、视频与输入证据，建立 Windows 3.x 版本/模式 checklist。
2. 按版本/模式执行有界启动与定向观测，保留实际到达点、失败及缺少
   前提；不在调研中静默实施 CPU、VMM 或其他架构扩张。
3. 按版本/模式调研 Windows 3.x 非 WOW 启动，形成依赖和可行性矩阵，
   明确未达边界与后续修复归属。
4. 复核原始介质不可变、观察工具影响与失败归因，交付 Windows 3.x
   调研及所需后续候选包，提交所有者决定是否单独准入实现。

这些是提议阶段，不是当前活动 S。准入时根据实际依赖划定有界 S；
新增机器执行行为按项目完整契约组要求验证，不采用 trace 叶子修补。

## 来源、约束与验收

遵循[来源与研究政策](../etc/operations/policy/source-policy.md)及
[架构规则](../rules/ARCHITECTURE.md)。取得介质前确认来源、使用和
再分发边界；保留版本、来源、SHA-256、大小、驱动和配置清单。
所有原始 guest/固件不可重编译替换、二进制修补或运行期热补丁。
正常 guest 执行和工作文件写入遵循政策；测试保留基线和可恢复副本。
任何对照环境都不能变成本产品的链接、运行或发布依赖。

产品继续采用 Win32/x86 /MT CCPU40；不引入 CPU30、第二模拟器、内核
驱动、CSRSS 替代、宿主系统修改或新的 helper。原始源、现有 adapter
和完整依赖合同优先。需要额外架构或资源时记录明确边界并重新准入，
不能以运行目标为由隐式突破源策略。

调研工具提供实际 production caller/provider 的可复现入口和
断言，涵盖启动、失败、模式切换和资源清理。运行证据
记录 guest 介质、启动命令、配置、构建身份、操作步骤、画面、返回
和限制。沿用当时正式 x86 构建、Console/Window、DOS/Win32/WOW、
生命周期与协议回归；若另行准入代码实现，交付遵守当时一致十文件
发布和恢复要求。
图形交互无法实测则相关验收保持未完成，不能用编译成功或 unit
fixture 替代“Windows 3.x 跑通”。本次 proposal 仅规划，不声称已
研究或验证任何 Windows 版本的兼容性。
