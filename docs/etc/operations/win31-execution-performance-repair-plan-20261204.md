# Win3.1 / Win95 implementation admission review — 2026-12-04

## Final disposition

T491 S1 and T491 are owner-closed. The [closure](../../history/m0-t491-closure.md)
records the final16-item dispositions and verified delivery. Earlier open or
candidate language below is historical and does not reopen work or authorize
unadmitted patches. No further production change followed main integration.

## Main-worktree takeover

The owner transfers the complete branch through19f5c13cb onto main19bddc801.
This supersedes the independent-worktree-only execution/publication restrictions
below, not their original-first necessity or approval requirements. Keep the
original 16-item ledger and continue its recorded dispositions; do not restart
completed investigations. Preserve main S20/S21 and all historical failed runs.
The integration checkpoint uses cached full build, coherent host publication
to assets/release and O:/WINNT/SYSTEM32, current Full, commit and push.
Do not copy tools/addons to O:/WINNT or treat side Full35 as merged Full36.
A-03 W1/W2 and A-04 remain diagnostic-only; heartbeat rejection and withdrawn
spool changes remain excluded. Resume only a bounded, evidence-backed next
step after integration. Reduce mirror difference and needless adaptation,
recover original interfaces/algorithms/semantics; report performance separately.

Main P2 resumes A-03 with current source projections and correct canonical EMS fixture callbacks. [Current evidence](../evidence/t491-s1/main-scalar-resume.md) records bounded contracts and three-scope timing; P3 subsequently completes the bounded guest comparison and does not admit the current combination; see [decision](../evidence/t491-s1/main-scalar-guest-decision.md).

## Owner-directed objective reset: original-first restoration

本段按用户最新指令重设整个 T491 的执行目标，优先于本文此前的准入判断。目标不是逐个实现旧候选，而是重新审视全部16项问题及已提交修复，尽可能恢复所选原版的语义、算法、数据结构、接口与设计思路，以最小、职责清楚且高效的现代宿主接法完成必要适配，并删除冗余逻辑、无意义状态转换与重复计算。保留完整任务范围，不以报告或单项测试替代交付。

顺序：原版合同和实际调用链重建 → 状态与生命周期简化 → 职责解耦及最小宿主接口 → 算法与重复计算清理 → 累计功能、性能与交付验收。S-01至S-06、D-01至D-03、A-01至A-06、V-01仅为本专题清单索引，不是MTSP阶段编号；正式活动阶段仍为M0 T491 S1。

每项必须区分：原版正常且无需修改；适配破坏原版合同；现代宿主确实不支持原版机制；已证实并影响实际功能的原版缺陷；证据不足。先排查适配、ABI、分支选择、生命周期和测试假设。原版正常时不因测试或旧适配不满意而改原版；适配有问题就修适配。不同原版后端的机制不能自动认作所选后端的语义等价实现。

逐项交付源码证据、原版与适配职责对照、真实触发条件、最小修改方案、保留/恢复/简化/撤销/不实施裁决。已提交改动不享有豁免，包括native EMS的提交策略、逻辑释放后内容、映射切换代价及新增接口；按证据修正，不盲目整体回退。不得增加错误恢复状态机、第二套状态权威、缓存或逐行校验来维持一个尚未证明必要的设计。测试验证合同，不能反过来定义合同。

优先减少镜像差异点位和增删行数、适配层规模与复杂度。新增或扩大生产镜像差异仍须具体逐点审批；此前批准只覆盖其具体范围。打印线程候选的实施申请已撤下，不再视作待批准即可实施，先重查原版完整保证与适配差异；心跳H1-H4继续排除。独立诊断依既有授权执行并清理。

每轮报告基线、时间/空间复杂度、绝对查询/计算/维护次数、重复实测耗时、镜像及适配代码增删、收益与代价。正确的小改进可保留，不设倍数门槛，不把局部提速宣传成端到端收益。无改动裁决报告零生产收益，不制造必须优化的任务。

仅用独立工作树、缓存、发布包、客体和日志，不干扰主树共享发布或O:/WINNT。验证过且获授权的修复独立提交；既有Full继续并保留失败，不因重审抹掉证据。完成所有清单项有证据的最终处置、必要修复、适用构建/Full/实际客体性能验收、证据保全、诊断清理及提交后才完成T491。待审批或缺验收不算完成。

[解析输出简化](../evidence/t491-s1/address-resolve-single-output.json)：零镜像改动，成功映射输出写入2→1，输出指针检查2→1，无新增状态。131000次模型查询及十轮原版集成通过；五对局部微测无一致普通地址提速，外部映射命中中位约改善2.6%。已通过正式构建、组件边界及四项独立包客体验证；后续累计包及完整客体测量见下方LTO证据，不能外推本项独立提速。

[局部链接优化](../evidence/t491-s1/address-lto.json)：三个编译单元保持源码不变，正式机器码每次高地址查询的两层适配调用2→0，无新增状态或镜像差异。五对局部微测普通高地址约68.6→25.6ms/1000万次；不外推客体提速。历史三单元候选为两个构建文件+6/-3，现已被下述两适配单元配置替代；该历史包正式构建及边界检查通过，34项Full通过，MIDI首次失败后专项对照通过；原失败保留。[实际标量五对测量](../evidence/t491-s1/address-lto-scalar.json)显示高地址读写改善，但低地址同页/跨页读取回退24%/40%；提交暂缓，正在用仅适配单元LTO隔离编译变换的影响，不直接回退。

[布局归因](../evidence/t491-s1/address-lto-layout.json)区分相同CCPU代码的位置效应与三单元编译变换。[最终五对客体测量](../evidence/t491-s1/address-lto-guest.json)20/20画面端点通过：Win95启动五对均快，配对中位-4.7%；Win31取消/关闭配对中位+54.1%/+22.5%，不宣称整体提速。三单元本轮结束，不提交该生产配置；下一步仅适配单元LTO隔离CCPU编译变换，保留已提交原版恢复。原Full MIDI失败和优化前后专项通过均保留。

[仅适配单元LTO](../evidence/t491-s1/adapter-lto.json)：一个构建文件+3/-3，CCPU恢复原/O2编译且无/GL；最终高地址调用2→1，O(1)查询/O(P)页表不变，新增状态0、镜像diff0、文件+512字节。正式构建89.9秒、131000查询模型、原版EMS/DIB合同、八组边界、媒体及SOL Options均通过。首次Win31/Win95预检因远程会话WAV设备为0受阻；环境恢复后的两项门禁均已通过，原失败保留。冻结A/B包已确认仅worker及其清单不同，两系统各五对、20样本100阶段画面端点已完成，见[本轮结果](../evidence/t491-s1/adapter-lto-guest.json)。Win95共享安装变化导致旧批次停止，冻结源重试独立统计。Full35/35单次通过；用户要求本轮后收口交接，不启动新实验。上一轮四个重复A/B包校验后清理35.6MB。

## Owner clarification: restoration and performance are separate decisions

2026-12-05 用户明确：恢复原版接口、逻辑、语义、数据结构与设计思路是首要目标，性能优化是第二个独立目标。正确性验证通过且恢复代价不高时，性能基本持平或微小波动应默认恢复；若恢复同时带来任意幅度的性能改善，应落实，不设最低收益门槛。只有同口径、可重复测量确认约10%–20%这样的明显退化，才专项归因并与用户讨论取舍；不得把单次波动或局部变化当成整体退化，也不能用微测持平宣称客体性能持平。

新增或扩大生产镜像差异的逐点审批、必要功能验收、独立发布和清理边界不变。此澄清取代此前将“没有稳定提速”本身作为原版恢复候选不实施理由的判断。原生 EMS 地址布局候选按恢复轨道继续：原版分配器及4KiB对齐保持，现代宿主的区域分段只在内存管理入口适配；性能成本单独披露，不增加恢复状态机。

[EMS原生地址恢复候选及完整证据](../evidence/t491-s1/canonical-ems-restoration.json)记录原版分配器集成、五个准备失败点、五对微测及四个待审批镜像点。功能合同通过；没有稳定微测提速不再作为拒绝恢复的理由，正式产品验收仍未完成。

[最终生产接法](../evidence/t491-s1/canonical-ems-production.json)取代上述四点镜像候选：通过 nt_mem 专用编译绑定恢复两个原版调用，完整镜像差异减少2点/11行，无新增持久状态。正式构建、最终生产源码合同及四项非音频客体门禁通过；后续累计功能及客体测量见LTO证据，原版恢复保持已提交。最终版五对局部实测：100次256KiB池创建/销毁中位7.124→7.757ms（+8.9%，每次约+6.3µs），查询无一致提速；作为原版结构恢复保留，不宣称客体提速。

[两次Win31真实工作量预算](../evidence/t491-s1/win31-address-work-budget.json)确认外部页表读取为0、高地址owner解析约4.69/4.71亿次；同页标量候选的查询减少预算约48%，不是耗时预测。[四份完整客体采样](../evidence/t491-s1/guest-address-work-counts.json)现已完成；Win95也无页表读取，保留观察器配置失败与正确重试。

[恢复候选产品准备](../evidence/t491-s1/canonical-ems-product-preparation.json)：独立构建、打包和媒体验收通过；控制缓存准备失败保留，客体执行另行验收，生产镜像仍未应用。

## Scope and authority

本次方案一致性与实施准入审查已完成；这不等于尚未编写的生产修复已经验证通过。本文是本专题唯一的执行顺序和准入清单，不替代仓库 CURRENT/QUEUE。[任务卡](win31-performance-task-cards-20261204.md)负责具体机制和定量预算，[S01 源码规格](../evidence/win31-performance-s01-implementation-spec-20261204.md)负责状态、生命周期和并发证据，[测量报告](../evidence/win31-execution-performance-recheck-20261204.md)负责历史观察。旧 R 编号仅为索引，不是另一套执行顺序。

范围覆盖已识别的内存、owner、事件、显示、心跳及验收链路，不宣称穷尽整个模拟器。执行顺序为状态机合同与必要清理 → 解耦 → 算法优化。某条镜像候选待审批不阻塞无依赖的适配工作。初始准入审查仅修改文档；后续实施结果以 CURRENT 和各项提交证据为准，不能将本段历史范围当作当前未实施。

## Applicable rules and resolved conflicts

Owner clarification: no new state machine is permitted, including supposedly safer error recovery. Prefer reducing mirror diff, adaptation source size and architectural complexity. Do not introduce recovery queues, retirement phases, retry frameworks or a generic lifecycle manager. Existing invariants and ownership boundaries may be repaired or simplified; a conditional defect does not by itself admit more machinery. New/expanded mirror points still require specific approval. COM and redirector investigation must obey this constraint.

| 规范/用户要求 | 本方案落地结论 |
| --- | --- |
| [架构规则](../../rules/ARCHITECTURE.md)、[架构设计](../../design/ARCHITECTURE.md)：依赖向内、单一所有者 | B compat 管映射资源；F session/组成层管准入和退出政策；A lib-win32 只保留通用线程机制。禁止 A 识别 compat owner，也不能借 callback 隐藏反向依赖。 |
| 同线程解耦、生命周期 | 不增加队列、后台线程或逐访问全量校验；复用当前绑定/资源清理机制。join 不在持锁区、自线程或回调中盲等；失败由既有退出所有者处理。 |
| 原始算法归属 | 显示 describe/apply 若获批仍在 C 原所有者；B 不复制 VGA 算法、私有布局或创建第二套状态权威。 |
| [编码规则](../../rules/CODING.md)、[编码设计](../../design/CODING.md)：宽度/借用 | 固定 ABI 宽度不变；native 指针仅局部同步借用。owner 状态不是跨回调持有 guest RAM 指针的许可。 |
| 编码规则旧优化条款与本次用户指令 | 用户明确性能、结构、可读性、可解释性、去重及复杂度改善均可独立纳入。因此本专题不采用旧的“加代码且没测出提速必撤回”一刀切规则；必须具体证明收益并披露代价，不能保留无收益的推测性复杂度。未修改全库规则。 |
| 编码规则历史镜像小改 standing approval 与用户最新指令 | 本专题新增/扩大生产镜像差异一律逐点审批；旧的一点小于100行许可不在本任务直接套用。独立诊断已统一批准，完成后清理。 |
| [测试规则](../../../test/README.md) | B 单元只用内层依赖/测试替身；涉及 F session 的组合 fixture 由外层测试所有者承担，不因已有 test/compat 先例继续反向依赖。真实客体入口属于 test/integration。 |
| 构建与隔离 | MSVC /MT Win32/x86 CCPU40；生产构建链 CMD。独立 build/cache/package/guest/log，不写 O:/WINNT，不读取变化中的共享 archive 充作严格 A/B。 |
| 文档与证据 | 项目文档 LF；镜像不做换行美化。证据与指令分离，审批以实际补丁为准，未实现候选不得称已合法验证。 |

## Per-task admission

Current original-first conditional-candidate decisions: [explicit dispositions and reopening criteria](../evidence/t491-s1/original-conditional-dispositions.json). S-02 original COM/spool candidates, S-04 speculative quick-arm rewrite, S-05 generation state, D-02 duplicate VGA model and D-03/A-06 blanket scheduler refactoring are **not to be implemented on present evidence**. This is not a proof that all corner cases are safe. Existing adapter repairs remain; canonical EMS restoration is committed in80a216cbf, while V-01 cumulative/performance acceptance remains active. No speculative candidate is a prerequisite for retaining verified simplifications.

“可实施”允许立即开始所列范围，测试是提交门槛；“缺合同测试”表示先完成明确反例再决定生产补丁；“需审批”不阻止外部合同/诊断；“条件暂缓”不是永久否定。

| ID | 当前准入 | 可执行范围及明确解除条件 |
| --- | --- | --- |
| S-01 | 固定输入及合同基础已实施 | 独立构建、原版/源码身份及诊断口径已记录；当前累计双包已核验。V-01 的完整显示终点仍须补齐，不能用客户端空 invalid region 替代。 |
| S-02 | 已实施适配校验简化；原版风险候选不实施 | 初始化后重复校验删除及线程合同保留。COM/spool 等未证明适配致因的原版退休候选按 original-conditional-dispositions 明确不实施，不再把它们表述成必须修完的开放生产缺陷。累计包验收归 V-01。 |
| S-03 | 逐页生命周期恢复已批准并集成；正式集成验收通过 | 此前整池提交与所选原版按页提交/撤销不一致，现已恢复。具体 E1/E2 补丁恢复原版分配/释放顺序；组成层退出合同候选无新增状态，真实 INT67 重用清零通过。旧版 Win31/Win95 验收不能转给新版本；独立组成层候选 Full 已35/35通过，用户已批准E1/E2并应用生产补丁；正式构建、四项合同通过，两份独立正式包一致，正式生产Full35/35及三次客体重用清零通过，参见 ems-production-full / ems-production-reuse。 |
| S-04 | 事件及 quick-arm 合同已有证据；真实影响未定 | notification/consumer、HALT/RESET、回调重新置位及 snapshot→producer→quick arm 的受控源码交错已验证；事件位未丢，实际触发率和退出 quick 的延迟界仍未证明。保留现有生产状态；不把空取局部收益当作状态修复，镜像修改仍需逐点审批。 |
| S-05 | 入口及 tick 合同已通过；实际重入未证明 | 原函数投影覆盖失效回调、布局依赖和 pending/debounce/apply/flush；注入只证明 clear-after-apply，不能冒充真实生产重入。保留既有状态；generation/新增模式状态机不实施；如证明真实可达丢请求，优先修正现有调用顺序或所有权边界，新增镜像点仍需审批。 |
| S-06 | 生命周期证据保留；H1–H4 已拒绝 | retained handle、未 resume、重复 stop、APC/失败和尾部 unbind；H1–H4 心跳候选已被用户明确拒绝，不应用、不再次请求该候选审批；未证明真实资源过早释放，不阻塞独立性能工作。 |
| D-01 | owner 直接所有权已实施 | owner 查找 O(R)→O(1)，资源归属保留；旧软件 alias/translate 接口已被 native EMS 方案取代，不能继续宣称这些退休接口仍存在。当前 resolve 外部页查询和 owner 生命周期证据保留，累计验收归 V-01。 |
| D-02 | 调用链与外部合同已记录；本批不抽取 | 模式选择有布局、回调恢复和宿主缓冲区副作用，check_win_size 已负责尺寸去重；不增加第二套 descriptor/cache，保留 C 所有者。 |
| D-03 | 服务入口合同已验证；保留既有职责边界 | time_tick/RtcTick 与图形、idle、串并口、软驱、DEM、声音逐项列输入输出和顺序；不新建服务框架。 |
| A-01 | 已提交原生直接寻址及 canonical EMS 恢复；当前两适配单元LTO已准入本轮交接 | fea04deb0覆盖原版0x110000保留区及wrap，低地址免owner及页表查询；80a216cbf恢复canonical EMS原版分配/释放入口，镜像减少2点/11行；25afd37e6消除resolver重复输出写入。历史三编译单元LTO已完成对照且不准入；当前配置仅覆盖两个适配单元，高地址调用2→1，查询仍O(1)，无新增镜像diff或状态，见[adapter-lto](../evidence/t491-s1/adapter-lto.json)。两版本证据不能混用，当前客体五对已完成，Full35已通过，阶段提交收口，见V-01。 |
| A-02 | 软件 alias 查询已消除；稀疏 backing 已集成，正式集成验收通过 | 不新增软件索引或同页缓存。逐页候选读热路径不增查询，提交/撤销扫描固定64页框关系，增加原生 section/view 操作以恢复原版释放和清零。资源元数据及代码增长均披露；实际端到端提速未证明，不将语义恢复冒充速度提升。 |
| A-03 | 当前读写组合候选不准入；保留原版生产实现 | 主树 P3 完成五对/系统的尝试，Win31 有4个完整配对且收益混合；Win95 仅1个完整配对、五个终点均偏慢，另4个样本画面不完整，不能宣称稳定提速或稳定回退。不是依据跨页微测单独否定，而是当前真实载荷证据不足以支持增加镜像diff。历史微测和失败样本保留，0生产修改；见[当前客体取舍](../evidence/t491-s1/main-scalar-guest-decision.md)。 |
| A-04 | 本轮不实施；保留既有原子消费路径 | acquire汇编、争用合同和独立包均有证据；Win31改善不一致、Win95结果混合，事件状态准入和镜像审批未完成。候选已按用户指令停测；主树P4核对当前相关源码身份未变，无新可区分假设，不重跑相同微测。不能阻塞已验证适配层修复，见[剩余项复核](../evidence/t491-s1/main-remaining-review.md)。 |
| A-05 | 整次应用跳过不实施；独立前端重复校验修复已提交 | Q 未证明，尺寸相同不代表回调恢复等副作用等价；不建缓存。resizeWindow 重复尺寸判断已核实原版同形，等尺寸适配路径已有零网格复制分支；本T不改该原版判断、不加缓存。已提交前端 palette 校验替代一次 decoded-pixel 扫描的独立适配修复；640×480每帧减少306944检查，Win95新版精确判定五对10/10完整，中位数下降但逐对混合；不宣称稳定整体提速，保留已证明的局部去重收益。 |
| A-06 | 整体 deadline 改写不实施；消费者特定候选另行准入 | 完成 D-03 消费者合同及 S-06 的不改变既有停启语义审查后，才申请 deadline 相位改动；已拒绝的心跳 H1–H4 不是前置依赖；明确合并、暂停/恢复、溢出及设备时序，不能拿回放当 UI 提速。 |
| V-01 | 两系统各五对完成；累计准入仍开放 | [20样本及冻结包](../evidence/t491-s1/address-lto-guest.json)完整核验，无替换样本。功能35项均有通过记录，初次Full MIDI失败另行保留，不声称无间歇性风险。三单元LTO因Win31不利结果暂不准入；仅适配编译范围对照、剩余候选裁决、最终清理和交付仍开放。 |

Current resize disposition: [original predicate and existing adapter fast paths](../evidence/t491-s1/resize-original-disposition.json).

Current measured result: [five complete Win95 pairs and costs](../evidence/t491-s1/display-win95-five-pairs-v2.json).

Current content review: [exact oracle v2 and preserved reanalysis](../evidence/t491-s1/win95-content-oracle-v2.json).

Current checkpoints: [E1/E2 and exact candidate](../evidence/t491-s1/ems-lifecycle-production-approval.json), [composition-owned failure contract](../evidence/t491-s1/ems-failure-composition-boundary.json), [candidate Full result](../evidence/t491-s1/ems-composition-full.json), [Win95 retained failure](../evidence/t491-s1/display-win95-recheck-stopped.json), [supplement limits](../evidence/t491-s1/display-win95-mismatch-supplement.json). These update the table without converting diagnostic validation into production acceptance.

## Historical first implementation batches and commit order

以下保留初始实施顺序，不是当前待执行清单。已完成项及替代设计以本文准入表、CURRENT 和提交证据为准；特别是旧 alias 列表／软件页索引预算不得用于当前 native EMS。当前 S-03/A-02 的按页 backing 候选以[原版函数集成](../evidence/t491-s1/ems-original-lifecycle.json)、[资源预算](../evidence/t491-s1/ems-alias-bound.json)和[并发边界](../evidence/t491-s1/ems-concurrency-boundary.json)为准，尚未进入生产。

1. **状态合同：owner 与映射。** 扩展 [thread_start_session_fixture.c](../../../test/integration/thread_start_session_fixture.c)：创建 suspended 子线程→父解绑→dispose→恢复；在 bind 检查与计数之间插入仅测试屏障；创建失败必须归还持有；退出 helper 不得被关闭准入自锁。该组合测试覆盖 F/B/A，不把 F 依赖塞入 B 单元。扩展 [physical_mapping_test.c](../../../test/compat/guest-memory/physical_mapping_test.c) 的纯 B 测试，剥离/外置其外层 session 组装依赖：初始化每个分配失败、alias-only、同范围更新、重叠撤销、一次翻译、源 remap、不同 owner、地址重用、重复 release+cleanup、LastError/errno。测试只固定合法合同，不把旧缺陷作为期望。先提交合同；证明缺陷的负例与对应修复同批转绿，不以失败 gate 宣告完成。
2. **剩余状态合同。** 扩展 [ccpu_event_consumers.c](../../../test/mvdm-host/softpc-new/base/ccpu386/ccpu_event_consumers.c) 的确定性交错；扩展 [softpc_event_thread_shutdown_fixture.c](../../../test/compat/worker/softpc_event_thread_shutdown_fixture.c) 的 retained-handle/尾部退出合同，以及 [softpc_delay_heartbeat_fixture.c](../../../test/mvdm-host/softpc-new/host/src/softpc_delay_heartbeat_fixture.c) 的暂停/恢复输入。显示外部 fixture 放 test/mvdm-host，覆盖实际生产分支，禁止复制原函数维护第二套实现。需要 hook 时用独立诊断副本并清理。仅模型测试不得冒充生产并发验证。
3. **状态修复独立提交。** 仅在批次1证明需要时，修改 src/compat/host_context.c、src/compat/thread_start.c 与 src/ntvdm-exe/session/session.c 的对应职责；不预先修改 lib-win32/thread/thread.c。每项报告缺陷复现、修复后结果和管理路径同步成本。映射释放修复限定 src/compat/physical_mapping.c。生产镜像修复先出点位审批材料，不混进本提交。
4. **解耦独立提交。** 修改 src/compat/physical_mapping.c 与 src/compat/include/host_context.h 的 opaque 私有资源引用。保留两个公共入口及 alias 顺序；不同时建页表、不改 c_GetPhyAdd。跨线程映射写入的调用者/锁或安全点合同必须可检查；未证明安全时不发布可释放新视图。D-02/D-03 先交付外部合同，生产抽取单独审批。
5. **算法独立提交。** A-01 只增加有单一维护入口的 remapped-page count；覆盖同值重写、恢复普通页、部分区间、溢出与 owner 切换。以相同输入比较旧/新解析结果和维护操作数，再测无插桩 A/B。A-02 暂缓；A-03…A-06 按各自合同/点位审批进入，互不夹带。
6. **累计验收。** 逐项提交后再做累计 V-01；失败候选回退自身，保留其他已验证修复。该顺序明确了下一步文件和退出条件，不需要再次笼统询问能否开始审查。

## Quantitative acceptance and accounting

全部任务的具体预算见任务卡；初始审查时正式修复实测收益为0（当时尚未实施）；后续映射与发布修复已有独立提交及量化证据，见 CURRENT，不能继续按未实施计0。现有计数诊断不是固定构建 A/B：插桩会改变 Yield/定时工作量，且旧链接未冻结全部 archive。

- S 类：记录权威字段/状态、管理同步与分配/释放次数、bytes/owner、失败/停止耗时；不要求伪造稳态提速。没有缺陷则以合同收口，不强加状态。
- D-01：owner 搜索 O(R)→O(1)，当前 R=1；每 resolve 目标减少1个节点，x86 私有引用约4 B，实际净空间按删除字段核算；公共 API 次数不变。
- A-01：普通 resolve 页槽查询1→0；控制路径仍 O(K) 并增加计数维护；额外约4 B/owner。空 alias 快路已经存在。
- A-02：已提交 native EMS 移除软件 alias 查询，普通解析 O(1)，页框切换为一次 unmap 加一次 map；不再使用初版软件页索引的64–192 KiB预算。当前按页 backing 候选保持读取路径不变，生命周期 O(F+A)，F≤64；x86 资源元数据预算4P+128字节（P=256时1152字节，未计结构对齐和内核资源），释放空闲 backing 的潜在节约为(P-L)×16 KiB。额外 section/view 调用是明确代价，尚无端到端提速结论。
- A-03：合格 word RMW 解析4→2，1000万次目标4000万→2000万；O(B)不变、空间O(1)。与 D-01/A-01 同一成本池，不能重复加收益。
- A-04：空取 E 次 RMW→E 次 acquire 读，H 次命中另加读；S-04 可能增加的每指令读必须计入。O(E+H)、O(1)。
- A-05：应用 M→M-Q；Q 未知时不虚填；固定字段比较 O(F)/O(F)，像素/复制减少另测。
- A-06：O(1) deadline 算术与状态，service 次数可能增加；回放提前0–116.789ms仅为机会变化，设备/CPU成本必须测。

计数版只测绝对工作量；耗时版不带诊断。每个客体至少5对交替 A/B，记录所有值、中位数和范围；启动、稳定操作、关闭、首像素和完整目标内容分别记录。没有完整绘制判据就标未测，不能用 IsWindowVisible 替代。使用统一构建输入/manifest/核心/guest 哈希，输出与缓存独立。无需为噪声内时间变化否定已证明的结构收益；稳定回归和新增成本必须明确评审。

## Mirror admission and delivery checklist

默认生产新增镜像点位/行数预算0/0；纯适配修复可先实施。基线固定工作提交与登记原版 blob，对每个函数/语义点记录 before/after 点位、增加A、删除D、A+D及实际 patch。机械 hunk 不是语义点，A-D不是差异规模；删除其他点位不能抵消新增。任一点新增/扩大均先报用户审批。恢复原版也要证明行为与每点范围，不预先声称减行。

待审批候选按原所有者分组准备，不能以组名替代逐点批准：nt_mem::FreeIntelMemory、sim32::host_sas_term；c_main 的 producer/quick-arm/快路检查及 c_cpu_take_event；nt_timer 的创建/终止/暂停与 deadline、nt_reset 恢复入口；nt_graph 死状态/失效完成、gfx_updt 回调失效、vga_mode describe/apply；ccpusas4 的各标量访问入口。没有实际 patch 就没有精确点位数及行数，禁止把这些候选名单说成全部已获准。

每项提交前检查：合同/负例通过；源文件与依赖所属层正确（含头文件、forced include、构建与链接提供者）；镜像基线和审批匹配；源码和证据分列；复杂度、空间、绝对工作量和时间/未测边界齐全。运行适用的构建边界审计及组件测试；真实能力由独立包 integration 证明。生产构建链不增加脚本语言依赖。

历史诊断包已清理，保留的脚本是复现材料而非仍可直接运行的发布包；重新验证先按当前源码重建独立输入。不得复用 O:/WINNT 或并发主树发布。文档检查失败若来自他人 CURRENT 改动，只报告阻塞，不修改他人状态以伪造通过。

## Review disposition

已消除旧 R/S 双重执行序列、诊断重复审批、先删原版死变量、默认先建 alias 页索引、立即合并镜像解析入口和立即抽取显示算法等冲突。保留逐任务具体假设与证伪条件。审查结论是可以立即执行上述合同和零镜像适配批次；生产镜像、并发缺陷与显示等价性仍有明示门槛，不能统称“全部验证合法”。这些门槛都有确定的测试/补丁产物，不再是开放式宏观调研。

## Review verification

2026-12-04：程序核对16个准入ID完整且唯一，三份同步文档所有相对链接存在、均为LF；git diff --check通过。全库 Verify-DocumentationGovernance 在 CURRENT active-packet 检查失败（found 0），故不能声称全库治理通过；未修改该文件。工作树同时出现他人的 src/addon/ntvdm64-386/ntvdm64.asm 改动，未触碰，也不计入本审查。此次只同步主计划、任务卡、S01规格；没有生产实现、构建、客体运行或发布，运行正确性和性能验收保留上述明确门槛。

执行裁决：[D-03 服务顺序与 A-06 不实施依据](../evidence/t491-s1/timer-service-contract.md)。不把更频繁调用误当纯收益；未来消费者特定修复仍可按证据独立准入。

执行审查：[标量与显示应用的具体准入边界](../evidence/t491-s1/scalar-display-review.md)。A-03 的解析按 translate/resolve 对计数；A-05 必须覆盖失效时已替换的回调恢复，尺寸相同不是充分条件。

执行证据入口：[映射所有权](../evidence/t491-s1/owner-mapping.md)、[普通地址快路](../evidence/t491-s1/normal-resolve.md)、[线程合同及初始化校验候选](../evidence/t491-s1/thread-admission-review.md)、[累计交付](../evidence/t491-s1/cumulative-delivery.md)、[操作计时与宿主绘制终点](../evidence/t491-s1/operation-measurements.md)。本表是现有任务的执行裁决，不新增另一套任务编号或缩小T491目标。

V-01 更新：[Win31 完整绘制五对](../evidence/t491-s1/win31-complete-paint.md)有混合收益；[Win95 十次收口](../evidence/t491-s1/win95-complete-paint.md)仅3次全部终点匹配，打开/菜单有效配对均偏慢。保留所有失败终点；缺失原因、累计回归信号和无插桩对照仍开放，Full通过不等于性能验收通过。

T491 f3528eab3 后续验收：独立冻结包 Full 正在运行于 build/t491-native-candidate/full；状态以该调用终态与逐门结果为准，不预报通过。下一组无插桩五对交替 Win31/Win95 操作测量已准备，67个输入镜像仅 NTVDM.EXE 不同；文件标记终点仍不替代完整绘制终点。四份已完成测试的重复发布包经镜像身份和无进程检查后删除，原始结果保留。生产实现与验收依据见[正式集成记录](../evidence/t491-s1/original-ems-production-integration.json)。


Original-first D-02/A-05 follow-up: [shared-bitmap versus full-frame transport audit](../evidence/t491-s1/scalar-display-review.md#original-first-display-architecture-preserve-damage-before-caching-vga-state) identifies2B explicit copying plusB pixel transport per actual publication. Quantify actual contribution before implementation; preserve original mode/callback logic and evaluate a minimal original-shaped shared-surface boundary before any delta protocol. No new recovery state machine or second VGA model is admitted.

Current formal integration acceptance: [production Full35/35](../evidence/t491-s1/ems-production-full.json) preserves the initial interruption and combines6+29 distinct passed gates with13 unchanged component identities. [Three formal guest EMS reuse trials](../evidence/t491-s1/ems-production-reuse.json) return all16KiB zero. V-01 task-level disposition, evidence cleanup and final delivery audit remain open.

Owner priority update: [addition-only address restoration audit](../evidence/t491-s1/external-memory-addition-restoration.json) precedes scalar workload experiments and pointer-result tuning. Trace the four concrete registration sites, original provider boundary and native placement/lifetimes; do not infer per-byte lookup necessity from the current adapter. Existing production repairs and acceptance remain preserved.

本轮按用户要求交接：[阶段清单](../evidence/t491-s1/round-handoff.md)与[最终Full35](../evidence/t491-s1/adapter-lto-full.json)。仅两适配单元LTO纳入，三单元配置不纳入；新标量实验不再启动，剩余机会由主树接手。此阶段交付不宣称整个T491全部机会已穷尽。
