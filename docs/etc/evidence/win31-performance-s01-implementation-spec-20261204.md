# S01 state, lifecycle and concurrency implementation specification — 2026-12-04

全任务实施卡与预算见 [全任务实施卡](../operations/win31-performance-task-cards-20261204.md)。用户统一批准独立诊断并要求清理；正式镜像扩展仍逐点审批。结构简化和维护收益是独立纳入依据，不设置最低提速门槛。

## Scope, evidence level and isolation

本记录把 [整改计划](../operations/win31-execution-performance-repair-plan-20261204.md) 的 S01 补到函数级实施规格。基于 HEAD a61b970777525b3ab1893a0999cd93046d240e9c 的只读审查，未改生产代码、未运行新的客体性能测试。已有实测见 [性能证据](win31-execution-performance-recheck-20261204.md)。

本轮新结论分为：**S** 源码直接证明；**I** 可构造的交错/生命周期风险，未声称实际客体已复现；**G** 明确的实施验收门槛。目标是先消除状态和寿命歧义，再重构职责，最后优化算法。某项不满足 G 时必须保留安全旧路径，不因计划要求强行绕过。

用户新增硬边界：所有需要运行的测试用独立暂存发布包、独立客体副本和日志；不得写入、覆盖、发布到 O:/WINNT，不停止那里的进程。启动前核实 executable/config/guest/log 的最终路径与包身份，不只检查脚本参数。清理只针对本次创建且 PID+创建时间+镜像路径吻合的进程、目录。构建输出亦独立，不使用主树共享缓存。当前阶段无需启动客体。源码哈希与静态引用检查见 [审查回执](t491-inputs/win31-performance-recheck-20261203/s01-source-audit.json)，该回执不是运行验证。

## Implementation admission

本文保留源码事实、推断和候选机制，不再维护另一套执行顺序。唯一准入与第一批文件清单见 [主计划](../operations/win31-execution-performance-repair-plan-20261204.md)。旧 S-M/S-E/S-G/S-T/D-E 标识仅是证据索引，统一执行编号为任务卡的 S-01…S-06、D-01…D-03、A-01…A-06、V-01。

所有下述镜像候选均为待审批设计；包括死变量删除、指针复位、quick-mode、generation、describe/apply、心跳接入。独立诊断 hook 已统一批准并须清理，不能混同生产批准。B owner 状态不得下沉到 A 通用线程库，C 显示算法不得移到 B；不新增退出政策或重复队列。

## 1. Owner and physical mapping

### State inventory and transitions

| 状态/字段 | 写入者 | 读者/用途 | 寿命及同步结论 |
| --- | --- | --- | --- |
| context.state/epoch | session_initialize/activate；escape_terminate_current；最终 dispose | thread_bind、资源注册等 | ACTIVE 是准入条件；context_valid 只查非空及 cleanup_count 上界，**不等于 ACTIVE** |
| TLS current_context/thread_owner | context_bind/unbind；thread_bind/release_thread_binding | 映射及其他适配服务 | TLS 身份与 owner 的有效寿命不同，不能凭 TLS 非空证明资源仍在 |
| threads.count/owner_count | bind 成功进入时增，解绑 hook 完成后减 | session_dispose_reason | 原子计数；仅覆盖已进入绑定的线程，不覆盖尚未运行的 suspended thunk |
| cleanups/cleanup_count | context_register；release_resources | 逆序清理 | 同函数+参数去重；列表操作无内部锁。清理后 count 清零，第二次 dispose 不再重复回调 |
| records、record.pages/base/page_count | mapping_initialize、VdmSetPhysRecStructs、release_owner | resolve | 全局链表，按 owner 分离；写/读没有内部同步 |
| aliases/source/destination/count | Map/Unmap、release_owner | translate/span_is_aliased | 同范围更新原节点；新节点插头；首个覆盖者获胜；只有一次翻译 |
| intelMem/headerTable/memInit、Start_of_M_area/Length | InitIntelMemory、FreeIntelMemory、host_sas_init/term | SAS/分配器 | FreeIntelMemory 先释放映射再释放 backing；当前不将 memInit/intelMem/headerTable 清空，host_sas_term 也未清空 Start_of_M_area |

主要证据：[host_context.c](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/host_context.c):11/93/187/201；[session.c](../../../src/ntvdm-exe/session/session.c):69；[physical_mapping.c](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/physical_mapping.c):24/66/91/122/177/203/231/268；[nt_mem.c](../../../src/mvdm-host/softpc.new/host/src/nt_mem.c):254/273/293；[sim32.c](../../../src/mvdm-host/softpc.new/host/src/sim32.c):594/611。

映射逻辑状态由资源存在性推导，不新增冗余 enum：
- **M0**：无 pages、无 alias。
- **MA**：alias-only，允许先 Map 后 initialize；已有合同覆盖。
- **MP**：pages 已初始化，无 alias。
- **MPA**：pages + alias。
- initialize：M0→MP、MA→MPA；重复 initialize 拒绝。
- Map/Unmap：M0↔MA、MP↔MPA；有重叠时按首命中，Unmap 必须精确匹配 base+count。
- release：任意状态→M0；原 cleanup 注册可保留，之后重复 release 应无作用。
- 只有 owner 不再被使用后，才释放 owner 存储；映射本身还可能因 FreeIntelMemory 提前退休，二者不等价。

### Actual callers and concurrency boundary

Map/Unmap 原调用在 nt_emm.c:393/450；Set 在 nt_mem.c:977/1040。重映射也通过 DPMI binding 和 WOW DIB 路径可达，不能把接口定义为仅供 Win31 主线程使用。thread_start.c 把父线程当前 owner 带到新线程，thread thunk 进入时才 bind，返回/显式退出完成 unbind。WOW 的 host_CreateThread 与 CCPU simstack 支持线程和模拟嵌套，不能把“这次测试主要一个 CPU 线程”推广成整个接口只会被一个线程调用。

session_dispose 的计数检查是防线，但 check→新 bind 之间没有内部关闭准入原语；create_bound 传给尚未运行线程的 owner 指针也没有独立 pending 引用。**I：必须验证组成层的启动/关闭串行规则，不把它写成已经复现的 UAF。** worker lifecycle 有退出所有者、VM rundown 和 watcher join；这些是命令/退出控制保证，不自动证明所有通用 thread_create 与 mapping caller 均串行。

FreeIntelMemory 是提前释放入口，不能只依靠 session_dispose 的 count=0。本轮未证明所有外部 mapping 写调用互斥，因此直接复用跨调用 host 指针的优化不得先行。

### Candidate mechanisms and prerequisites

**S-M1（仅限适配层，先用测试固定语义）：** 把映射状态的单一归属放进 owner 私有资源对象；先仅封装现有 records/aliases 行为，不同时换算法。建议 opaque physical_mapping_state，成员为 normal backing/page metadata/alias head，NULL page storage 表示尚未初始化。一次 cleanup 注册，不复制 ACTIVE/epoch；保留 alias-only、精确 Unmap、一次 translate、LastError/errno 语义。显式 release 清空资源但不制造悬挂 owner 引用。对外 API 签名不变，迁移不改变查询顺序。此补丁必须在 S-M2 的寿命合同已验证后才启用直接引用热路径。

**S-M2（先正确性测试，后选择最小补丁）：** 扩展 thread_start_session_fixture：创建 suspended 子线程→父解绑→尝试 dispose→恢复子线程；并在 bind 检查之后、count 增加之前插入受控屏障，与 dispose 交错。若组成层允许此序列且当前测试失败，在管理路径增加“创建准入/退休”协议：创建前持有 owner reservation，成功进入 bind 转成 active binding，创建失败释放；dispose 先关闭准入，再确认 pending+active=0。只在管理路径同步，禁止每字节加锁。普通 active_bind 与 dispose 也使用同一准入门。退出 helper 的特许清理绑定需在关闭准入前建立或使用明确 cleanup admission；不能一律拒绝导致关闭自锁。用户关闭失败不销毁仍被引用的 owner。若证明生产层严格串行，则用契约测试固定它，无需引入通用 reservation 框架。

**S-M3（释放幂等与初始化失败，待审批补丁设计）：** FreeIntelMemory 仅释放本次确已取得的 mapping/backing/headerTable，释放后清空句柄/指针并置 memInit=FALSE；host_sas_term 成功后清空 Start_of_M_area、Length、reserve_for_sas。先覆盖 headerTable 申请失败、mapping_initialize 失败、正常 term、重复 term 和 re-init。必须确认 MaxIntelMemorySize/base 的初始化次序，不能用清空指针掩盖尚活跃 CPU。重新初始化是测试合同，不能据此宣称整个 SoftPC 已支持同进程重启。ccpusas4.c:sas_term 还根据 host_sas_term 返回值决定另一分支的 free，必须保留当前返回值协议，不能清理 host 指针时顺便触发二次 free。

G：新映射视图发布前，Map/Unmap/Set 的线程 ID、当前执行入口及 ICA 持锁规则要有隔离运行记录或可检查的调用合同。未证明串行时，控制路径用已有 guest execution 安全点串行提交，禁止未协调地释放旧视图；若无法接入，该候选暂不开启，保留解析旧路径。

## 2. CCPU event state and wake lifecycle

| 状态 | 生产者/消费者 | 不变量 |
| --- | --- | --- |
| cpu_interrupt_map | c_cpu_interrupt 的 atomic OR；CPU 的 atomic take/clear | 表示待处理种类，不是次数队列；同 bit 可合并 |
| quick_mode | CPU 指令/控制路径，**以及 c_cpu_interrupt 外部生产者** | 当前是普通 BOOL，既是派生执行快路状态又承担跨线程打断提示 |
| start_trap/debug_exception_pending/nr_inst_break/IF | CPU 状态与指令处理 | 独立于外部事件，不能删掉以简化 pending 检查 |
| ccpu_wake_event | worker begin 创建；producer SetEvent；HLT wait；worker cleanup 关闭 | auto-reset 唤醒令牌不是 pending 的副本；wake 可被消费而 IRQ 因 IF=0 仍待处理 |
| simstack.level/completed、potentialNewThread | ntthread 的 simulate/unsimulate/thread entry/exit | 支持嵌套模拟；局部事件快照不能跨回调一直使用 |

来源：[c_main.c](../../../src/mvdm-host/softpc.new/base/ccpu386/c_main.c):260–281/4048/4397/4620/4799；[mvdm_softpc_ccpu_wait.c](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/mvdm_softpc_ccpu_wait.c)；[ntthread.c](../../../src/mvdm-host/softpc.new/base/ccpu386/ntthread.c):131。

正常消费顺序 RESET→SIGIO→timer→SAD→trap/debug→IF 允许的 HW；HLT 不领取 RESET/HW，只观察它们以离开 halt，再由正常路径处理。take 在回调前清 bit，回调重新 raise 的同 bit 必须保留。IF=0 不领取 HW。事件检查后、wait 前的 SetEvent 不会丢，因为 auto-reset event 保留信号直到 wait；但这不证明所有 quick-mode 交错安全。

**I：可构造的 quick-mode 交错**：CPU snapshot=0 → producer OR pending、quick_mode=FALSE、SetEvent → CPU quick_mode=TRUE → 下一指令按 quick_mode 跳过慢路。代码中没有把上述快路武装与 pending 联合原子化；这是待受控交错验证的窗口，不声称它解释了当前慢操作。普通 BOOL 跨线程访问本身也缺乏明确内存模型合同。

**S-E1：先建立生产者/消费者契约并测试此窗口。** 用现有 ccpu_event_consumers.c 的提取生产函数测试，增加恰在 snapshot 后的 producer 屏障，验证有界指令内消费；同时测正常/HALT、IF0→1、回调重置位、多 producer 和 RESET 优先级。不用 sleep 赌概率，不把本模型测试当真实性能数据。

**D-E1：待交错测试及镜像审批的正确性候选。** quick_mode 只由 CPU 写，保持 trap 等 CPU 语义；每次快路跳转还以明确 acquire 的 pending 读取确认无事件，producer 仅发布 pending 后 signal。初版可复用现有 atomic snapshot 保证正确，再在 A 阶段换为目标 MSVC/x86 可证明的 acquire load；不得把 volatile 当通用同步证明。这会新增快路读，必须报告每条经过该分支指令新增读取量与时间；若显著变慢，保留验证结果并再设计联合状态字/CAS，不将性能倒退静默交付。不要简单把两边写 quick_mode 都改 Interlocked 后宣称解决检查-武装竞争。

A-E1 的空取快路只能随后做：空 bit 时无 atomic RMW，命中仍原子领取，保持回调后重新检查。任何批量清空事件字的方案不在本计划内。

## 3. Display state, dependencies and reentry

| 状态 | 实际作用/写入边界 | 清理决定 |
| --- | --- | --- |
| PCDisplay.mode_change_required | flag_mode_change_required/reset_paint_routines 置位；nt_graphics_tick 在 choose 返回后清位 | 保留；还决定是否允许快照/滚动与绘制 |
| mode_change_now | nt_graphics_tick 设置/递减；nt_init_adaptor 清零 | 保留为防抖剩余 tick，不能与 required 简单合并 |
| ega_tick_delay | nt_graph.c 声明、初始化、刷新后赋值；全 src 搜索无读取 | **S：死状态，但删除原版会增加镜像 diff，默认保留** |
| flush_count | text/graphics 的刷新计数；resize/refresh 入口也会清零 | 保留，属刷新相位而非模式身份 |
| update_alg 的 mark/scroll/calc 回调 | invalidation 换成 simple/dummy；choose/set_update_routine 恢复 | 行为状态，与 dirty flag 联动，不能只清 flag 不恢复回调 |
| PCDisplay 布局、EGA_CPU.chain、screen_ptr、paint routine | 端口处理、choose_vga_display_mode | 配置和应用副作用必须解耦 |
| palette/dirty/full-refresh | 调色板及写像素路径 | 与模式无效独立；1000000 仅 full-refresh 哨兵 |

源：[nt_graph.c](../../../src/mvdm-host/softpc.new/host/src/nt_graph.c):630/881/1027/1064；[gfx_updt.c](../../../src/mvdm-host/softpc.new/base/video/gfx_updt.c):758/788；[gvi.h](../../../src/mvdm-host/softpc.new/base/inc/gvi.h):421；[vga_prts.c](../../../src/mvdm-host/softpc.new/base/video/vga_prts.c):1172；[vga_mode.c](../../../src/mvdm-host/softpc.new/base/video/vga_mode.c):474–584。

合法阶段由现有字段推导：clean(required=0,countdown=0)；pending(1,0)；debouncing(1,>0)；apply 期间仍 required=1，回调应用后清零。nt_init_adaptor 可把 countdown 清零而 required 保留，表示重新 pending。不要新增 phase enum 与两份旧字段并存。

**重要修正：chain4 不能预先归类为纯 CPU 访问变化。** choose_vga_display_mode 直接使用 chain4/seq_chain4/memory_chained 计算 offset_per_line、wrap、screen pointer、update/paint。此前“普通 chain4 可跳过模式失效”只能是等价性检验后的结果，不是已成立前提。

**S-G1（历史候选；按新增镜像约束默认不实施）：** 只删 ega_tick_delay 的声明及两处写入；mode_change_now 的初始化保留。静态引用检查和目标构建即可，低影响死状态不另写镜像式单测。复杂度不变，源级 1 个 int/2 处赋值减少；/O2 可能早已消除，禁止承诺耗时收益。

**S-G2（状态契约）：** 用固定 tick/寄存器输入的测试覆盖 pending→countdown→apply→flush，验证 invalidation 的 5 个 mark 回调、2 个 scroll 回调和 calc reset 的不同作用。测试 choose 回调期间再次 invalidation 的情况：当前无请求代号，最终清零可能抹掉新请求。若确有重入，用 request generation 与 applied generation 在 apply 边界确认，或在串行执行边界禁止/排队该重入；不要无条件在每像素路径检查 generation。外部前端不得直接触发 choose。

**D-G1（函数级抽取）：** 将 choose_vga_display_mode 拆成 describe_vga_scanout(input) 的纯计算和 apply_vga_scanout(desc) 的副作用；描述至少含 stride/chain组织、wrap、split、mode index、screen plane selection、update/mark/scroll选择、paint mode/height。初版仍每次 apply 和 full refresh，保持行为一致。未知配置维度走旧完整路径。A-G1 只在完整描述等价且 CPU/视频写语义已更新时跳过无效 apply/防抖。无需一开始改所有 VGA setter。

线程：host_timer_event 由 CCPU 的普通或 HLT 消费路径执行，经 working_video_funcs.graphics_tick 调用 nt_graphics_tick；心跳线程只发布该事件。端口写也由客体执行触发。但 WOW 模拟嵌套与退出 helper 仍存在，不能宣称所有图形全局天然线程安全；进入 apply 的重入测试与退出停止保证必须先通过。

## 4. Heartbeat lifecycle and time state

| 状态 | 所有者/同步 | 必须保留的区别 |
| --- | --- | --- |
| HeartBeatResumes | Resume/Suspend 在 HBSuspendCS 下增减 | 活跃使用计数，**不是注释所称的 suspend count**；零边界发信号 |
| hHBSuspendEvent/hHBResumeEvent | TimerInit 创建 auto-reset event；heartbeat wait 消费 | 控制请求令牌，不等于线程已经暂停；Suspend 不等待暂停完成 |
| CurrHeartBeat/CumUSec/CreepUSec/CreepTicCount | heartbeat，部分 init/reinit；ICA 保护相关操作 | 实时采样、理想累积和漂移校正不同，不能合并成单时钟 |
| TimerEventUSec | init/reinit 与 heartbeat 外层到期判断 | host_timer_event 服务节拍，不等于 time_tick 的虚拟硬件时间 |
| bDoingTicInterrupt | ICA 锁内 heart tick；时间查询读取 | 快照有效区间，不代表整个心跳线程存在 |
| ThreadInfo.HeartBeat.Handle/ID | 创建；DelayHeartBeat alerted 分支自己关闭并清空；TerminateHeartBeat 读取 | 公开句柄寿命与线程 native exit/解绑完成不是同一时刻 |

host_timer_event 同时服务图形、idle、串口、打印机、软驱、DEM、时间采样及声音；Win32_host_timer 在发布事件前已执行 time_tick/RtcTick。因此改 TimerEventUSec 不是一个只影响画面的开关。CurrHeartBeat 的 EOI/WOW idle 读在 nt_eoi.c 的 ICA 锁内；不能仅据 64 位全局字段就在 x86 上判定所有读都有撕裂缺陷。

**S-T1（优先于调度优化）：** 复用事件线程已采用的 retained-handle 机制给心跳建立“创建未启动/运行/停止请求/已 join”生命周期。在 host_timer_init 创建、nt_reset.c:151 恢复的接缝保留独立 native handle；目标线程可关闭公开 handle，但关闭者等待 retained handle，必须检查成功，覆盖最终 thread thunk unbind。TerminateHeartBeat 当前 10 秒 alertable wait 忽略结果，不能把 timeout/APC/failed 当退出完成；失败时不继续 GfxCloseDown 和 wake_event 释放，保留资源并向现有终止失败策略返回/终止进程，禁止带活线程返回可复用 session。自线程 stop 不能 join 自己，明确委托退出 owner 或走不可返回终止路径。不存在/尚未启动的启动失败要独立处理，不 resume 客体只为清理。

复用 [softpc_event_thread_shutdown_fixture.c](../../../test/compat/worker/softpc_event_thread_shutdown_fixture.c) 的“公开句柄提前关、线程尾部延迟”反例；心跳版本还测重复 stop、wait failure/APC、未 resume、当前线程 stop。这是寿命合同，不是性能提速补丁。

**S-T2：** 修正 Resume/Suspend 注释和命名含义，保持零交叉行为；用平衡/嵌套/重复 pause/resume 测试明确不平衡调用策略。未经调用者合同核实，不把负计数直接钳零，也不改为布尔量。只有维护入口负责计数，不在每 tick 验证整个生命周期。

**D-T1：** 将 pending heartbeat service 与 guest time_tick/RtcTick 的职责写成独立内部函数，初版调用顺序不变。**A-T1** 再实现纯 deadline 算法：到期时 next += (floor((now-next)/period)+1)*period，并只发布一个合并 service 请求；长暂停恢复继续按现有 reinit 语义。时钟单调、period>0、溢出边界要处理。该候选仍影响所有 service 消费者，必须运行时间/设备回归，而非只看图形更快。

## 5. Concurrency graph and release ordering

可读的实际链：
- entry → session_initialize → wait_begin → worker/session activate/bind → 原 host init → heartbeat/event producer；
- heartbeat → atomic pending → auto-reset wake → CPU normal/HLT → host_timer_event → graphics；
- guest 指令/BOP/WOW thunk → memory/EMS 更新 → 当前 byte resolver；
- exit request → 唯一 exit_owner → VM ingress/rundown → frontend close → original event join → heartbeat stop → GfxCloseDown → worker cleanup/wake close → thread unbind → session dispose。
- 原始错误/终止入口先 host_applClose 再 longjmp；不能因为跳回 worker 就跳过原 host 关闭。
- guest memory backing 还可经 SAS term 提前释放，这条边必须独立于上述最终 session dispose 检查。

存在的保证：event join 有 retained handle；命令 ingress 有 rundown；session dispose 拒绝已绑定线程。**不存在的通用保证**：映射内部读写锁、pending thread-create 的 owner reservation、心跳 stop 的成功确认、quick-mode 原子武装。不能用已有一个保证替代另一个。

无需给所有路径加锁。管理路径解决准入/退休；CPU 热路径用稳定资源与明确原子读；映射变更串行安全点；显示由执行上下文应用。尚未证明安全点覆盖的映射候选维持旧算法，不能用每次访问全量验证作为替代。

## 6. Review disposition and implementation checks

首批文件、独立提交顺序及全部16项准入以主计划为准。本文源码审查不能替代尚未运行的并发合同；未观察到 mapping mutation 不能证明其串行。下一步确定性验证为：

1. suspended-create、bind/dispose 与失败回收屏障；若外层保证不可达，固定该合同，不引入 reservation。
2. mapping alias-only、重叠撤销、source remap、初始化失败及释放重用；发布新视图前证明变更线程/锁或安全点合同。
3. quick-mode 交错、IF/RESET/HALT/回调重置位，以及目标编译器实际 acquire 代码生成。
4. 显示真实分支依赖与 apply 重入；没有可达丢请求证据不添加 generation。chain4 不能预判为纯 CPU 变化。
5. retained handle/线程尾部 unbind、pause/resume/未启动/失败停止；借用现有机械机制，保留外层退出政策。

诊断数据与预算见任务卡；严格候选 A/B 尚未实施。源码事实、推断风险、已运行的测试和未来验收必须分列。代码可实施性与代码已验证不是同一结论。
