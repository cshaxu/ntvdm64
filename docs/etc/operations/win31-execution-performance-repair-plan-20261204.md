# Win3.1 / Win95 implementation admission review — 2026-12-04

## Scope and authority

本次方案一致性与实施准入审查已完成；这不等于尚未编写的生产修复已经验证通过。本文是本专题唯一的执行顺序和准入清单，不替代仓库 CURRENT/QUEUE。[任务卡](win31-performance-task-cards-20261204.md)负责具体机制和定量预算，[S01 源码规格](../evidence/win31-performance-s01-implementation-spec-20261204.md)负责状态、生命周期和并发证据，[测量报告](../evidence/win31-execution-performance-recheck-20261204.md)负责历史观察。旧 R 编号仅为索引，不是另一套执行顺序。

范围覆盖已识别的内存、owner、事件、显示、心跳及验收链路，不宣称穷尽整个模拟器。执行顺序为状态机合同与必要清理 → 解耦 → 算法优化。某条镜像候选待审批不阻塞无依赖的适配工作。初始准入审查仅修改文档；后续实施结果以 CURRENT 和各项提交证据为准，不能将本段历史范围当作当前未实施。

## Applicable rules and resolved conflicts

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

“可实施”允许立即开始所列范围，测试是提交门槛；“缺合同测试”表示先完成明确反例再决定生产补丁；“需审批”不阻止外部合同/诊断；“条件暂缓”不是永久否定。

| ID | 当前准入 | 可执行范围及明确解除条件 |
| --- | --- | --- |
| S-01 | 可实施 | 固定输入、源码/原版身份、合同 fixtures 和计数口径；诊断无需再次审批。重建独立包，已清理的旧二进制不能直接复跑。 |
| S-02 | 缺合同测试 | suspended child、bind/count/dispose 屏障及创建失败测试先行。可达失败才增加 B/F 管理路径 reservation；若组成层严格串行则固定合同，不增加字段。 |
| S-03 | 可实施适配合同与最小清理 | initialize/release/cleanup 幂等、分配失败、alias-only、owner 重用；只修复被测试证明的适配缺口。nt_mem/sim32 复位另需审批。 |
| S-04 | 缺合同测试；生产需审批 | snapshot→producer→quick arm、IF、RESET、HALT 和回调重新置位。确认缺陷及实际 acquire 代码生成后提交 c_main 逐点补丁。 |
| S-05 | 入口及 tick 合同已通过；实际重入未证明 | 原函数投影覆盖失效回调、布局依赖和 pending/debounce/apply/flush；注入只证明 clear-after-apply，不能冒充真实生产重入。保留既有状态；generation 仅在真实可达丢请求后申请，生产镜像仍需审批。 |
| S-06 | 生命周期证据保留；H1–H4 已拒绝 | retained handle、未 resume、重复 stop、APC/失败和尾部 unbind；H1–H4 心跳候选已被用户明确拒绝，不应用、不再次请求该候选审批；未证明真实资源过早释放，不阻塞独立性能工作。 |
| D-01 | 设计可实施；生产依赖 S-02/S-03 | B owner 私有 mapping state，公共 translate/resolve ABI 不变；先保持算法。通过退休、失败、一次翻译合同后启用直接引用。 |
| D-02 | 可实施依赖表/外部差分；抽取需审批 | 完整 descriptor 覆盖 chain/stride/wrap/split/plane/回调选择；生产算法保留 C 所有者。未覆盖输入继续原路径。 |
| D-03 | 服务入口合同已验证；保留既有职责边界 | time_tick/RtcTick 与图形、idle、串并口、软驱、DEM、声音逐项列输入输出和顺序；不新建服务框架。 |
| A-01 | 设计可实施；依赖 D-01 与映射合同 | 普通地址快速否定，仅改 B；Set/Map/Unmap 维护派生计数，测试重写/恢复/区间后启用。现有空 alias 快路不重复申领收益。 |
| A-02 | 条件暂缓 | 当前目标实测 alias 扫描为0。强制 EMS 负载证明实际搜索成本或明确复杂度需求后，再实现页索引；先验重叠优先级/源映射依赖和空间成本。 |
| A-03 | 需生产镜像逐点审批 | 普通 RAM 标量范围解析；先准备 phyR/write_word 等真实 patch、跨页/A20/MMIO/故障顺序测试，不跨回调留指针。 |
| A-04 | 需生产镜像逐点审批 | S-04 合同通过后申请 c_cpu_take_event 空取读优化；先验证 acquire 编译结果，不用另一次 RMW 假装廉价读取。 |
| A-05 | 缺等价合同且需审批 | S-05/D-02 证明完整配置等价及实际 Q 后申请跳过应用；不能从模式应用次数推导所有调用都可删。 |
| A-06 | 整体 deadline 改写不实施；消费者特定候选另行准入 | 完成 D-03 消费者合同及 S-06 的不改变既有停启语义审查后，才申请 deadline 相位改动；已拒绝的心跳 H1–H4 不是前置依赖；明确合并、暂停/恢复、溢出及设备时序，不能拿回放当 UI 提速。 |
| V-01 | 可实施基线准备；验收依赖候选 | 每项独立提交，累计独立包 A/B，完整绘制与关闭终点；未获批镜像点不进入发布。 |

## First implementation batches and commit order

1. **状态合同：owner 与映射。** 扩展 [thread_start_session_fixture.c](../../../test/adapter-mvdm-host-out/thread_start_session_fixture.c)：创建 suspended 子线程→父解绑→dispose→恢复；在 bind 检查与计数之间插入仅测试屏障；创建失败必须归还持有；退出 helper 不得被关闭准入自锁。该组合测试覆盖 F/B/A，不把 F 依赖塞入 B 单元。扩展 [physical_mapping_test.c](../../../test/compat/physical_mapping_test.c) 的纯 B 测试，剥离/外置其外层 session 组装依赖：初始化每个分配失败、alias-only、同范围更新、重叠撤销、一次翻译、源 remap、不同 owner、地址重用、重复 release+cleanup、LastError/errno。测试只固定合法合同，不把旧缺陷作为期望。先提交合同；证明缺陷的负例与对应修复同批转绿，不以失败 gate 宣告完成。
2. **剩余状态合同。** 扩展 [ccpu_event_consumers.c](../../../test/mvdm-host/ccpu_event_consumers.c) 的确定性交错；扩展 [softpc_event_thread_shutdown_fixture.c](../../../test/compat/softpc_event_thread_shutdown_fixture.c) 的 retained-handle/尾部退出合同，以及 [softpc_delay_heartbeat_fixture.c](../../../test/mvdm-host/softpc_delay_heartbeat_fixture.c) 的暂停/恢复输入。显示外部 fixture 放 test/mvdm-host，覆盖实际生产分支，禁止复制原函数维护第二套实现。需要 hook 时用独立诊断副本并清理。仅模型测试不得冒充生产并发验证。
3. **状态修复独立提交。** 仅在批次1证明需要时，修改 src/compat/host_context.c、src/compat/thread_start.c 与 src/ntvdm-exe/session/session.c 的对应职责；不预先修改 lib-win32/thread/thread.c。每项报告缺陷复现、修复后结果和管理路径同步成本。映射释放修复限定 src/compat/physical_mapping.c。生产镜像修复先出点位审批材料，不混进本提交。
4. **解耦独立提交。** 修改 src/compat/physical_mapping.c 与 src/compat/include/host_context.h 的 opaque 私有资源引用。保留两个公共入口及 alias 顺序；不同时建页表、不改 c_GetPhyAdd。跨线程映射写入的调用者/锁或安全点合同必须可检查；未证明安全时不发布可释放新视图。D-02/D-03 先交付外部合同，生产抽取单独审批。
5. **算法独立提交。** A-01 只增加有单一维护入口的 remapped-page count；覆盖同值重写、恢复普通页、部分区间、溢出与 owner 切换。以相同输入比较旧/新解析结果和维护操作数，再测无插桩 A/B。A-02 暂缓；A-03…A-06 按各自合同/点位审批进入，互不夹带。
6. **累计验收。** 逐项提交后再做累计 V-01；失败候选回退自身，保留其他已验证修复。该顺序明确了下一步文件和退出条件，不需要再次笼统询问能否开始审查。

## Quantitative acceptance and accounting

全部任务的具体预算见任务卡；初始审查时正式修复实测收益为0（当时尚未实施）；后续映射与发布修复已有独立提交及量化证据，见 CURRENT，不能继续按未实施计0。现有计数诊断不是固定构建 A/B：插桩会改变 Yield/定时工作量，且旧链接未冻结全部 archive。

- S 类：记录权威字段/状态、管理同步与分配/释放次数、bytes/owner、失败/停止耗时；不要求伪造稳态提速。没有缺陷则以合同收口，不强加状态。
- D-01：owner 搜索 O(R)→O(1)，当前 R=1；每 resolve 目标减少1个节点，x86 私有引用约4 B，实际净空间按删除字段核算；公共 API 次数不变。
- A-01：普通 resolve 页槽查询1→0；控制路径仍 O(K) 并增加计数维护；额外约4 B/owner。空 alias 快路已经存在。
- A-02：查询 O(A+R)→O(1)，控制路径初版 O(KA)，64 MiB 例额外64–192 KiB；当前真实目标负载收益预算0，不能隐藏启动/切换成本。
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
