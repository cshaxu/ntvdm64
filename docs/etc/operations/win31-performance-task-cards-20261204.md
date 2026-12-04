# Full task implementation cards and performance budgets — 2026-12-04

## Admission authority

逐项准入、规范冲突裁决、第一批文件和提交顺序统一见 [实施准入主计划](win31-execution-performance-repair-plan-20261204.md)。本文件负责机制与预算，不再单独授权生产修改。下面“位置”包括审查/测试位置，不等于所有文件都要修改。

## Decision and accounting rules

覆盖 [主计划](win31-execution-performance-repair-plan-20261204.md) 的全部 S/D/A/V 任务及旧 R00–R07，不只 S01。状态与具体反例依 [S01 规格](../evidence/win31-performance-s01-implementation-spec-20261204.md)。本文将尚未证实的收益从默认预算剔除，不把每项都填成一个无根据的正百分比。

**新的实测改变优先级：**重复的 Win31/Win95 启动、桌面、记事本负载未观察到 EMS/重映射命中，因此先减少普通地址成本；别名页索引不再是该负载的默认首项算法工程。事件空取确有大量重复工作，正确性前置完成后再优化。模式应用有实际发生，但是否能省略尚须配置等价验证。

预算三栏含义：
- **计入交付的性能收益：当前全部 0。** 本轮是诊断/预算，没有经过 A/B 的正式性能修复。
- **可计算的机会量级：**实际调用数乘独立微测成本，或固定心跳序列回放；用于排序，不能称为严格上界或实测节省。
- **候选敏感性预算：**假设能消除成本的 25%/50% 等情况，明确是假设，供候选成本门槛使用；候选真正 A/B 后替换。没有数据支持的项目给 0 或明确条件式，不捏造端到端倍率。

映射查询和范围解析共用同一成本池，不能重复相加。事件状态修复可能增加快路读；额外读/管理/缓存失效/分支成本必须从事件空取收益中扣除。显示防抖和定时相位影响同一等待链，也不能相加。


### 纳入标准（用户再次明确，2026-12-04）

性能、架构简化、可读性、可解释性、重复/不必要计算减少、时间或空间复杂度改善，均是独立纳入理由。不设置整体倍数或最低提速百分比；25%/50%仅用于成本敏感性计算，不是验收门槛。正确性与收益/代价评审通过后，即使整体耗时差落在噪声内，也可按其实际结构、局部或维护收益独立纳入；不能把“没测出整体变快”当作无价值。只有不存在所述收益、代价不合理或正确性失败时才撤回对应版本。

每张卡追加统一非时间收益记录：独立状态/重复职责/重复路径数量、源/目标职责归属、调用或扫描数量、时间/空间复杂度、可解释的不变量与源码规模。无法量化的可读性改善给出具体 before/after 例子，不伪造分数。

镜像审批约束不变；原版死状态清理仍保留为可申请审批的维护收益候选，不因运行收益0而从清单消失。诊断改动已获用户统一批准，限独立副本并在完成后清理；正式修复新增或扩大镜像点位仍需逐点批准。
## Inputs and new measurements

独立诊断根：build/win31-performance-recheck-20261203/budget-study。只读使用现有构建输入，链接输出、包副本、guest 和日志均独立；没有生产源码改动，不写 O:/WINNT。第一次 staging 参数不合法、第二次实际仍运行原二进制得到全零计数，均剔除；随后验证 staged manifest InputSha 与诊断输入匹配后才计入。独立 event 链接曾失败，修正路径及原 stubs 链接顺序后才运行；失败记录保留，不算实测结果。

记录与可复算数据：
- [映射调用微测](../evidence/t491-inputs/win31-performance-recheck-20261203/budget-study/mapping-cost-summary.json)：原 physical_mapping.c + host_context.c，/O2，5 轮、每轮 100 万对调用，每场景 200 万 API 调用。包括循环和 volatile sink，不等于 guest 指令耗时。
- [真实映射计数](../evidence/t491-inputs/win31-performance-recheck-20261203/budget-study/guest-mapping-summary.json)：两个客体各 2 次。c0–4 为初始化/释放/Map/Unmap/Set，c5/6 为 translate/resolve，c8/9 为 owner/alias 扫描，c10/11 为命中。
- [deadline 回放](../evidence/t491-inputs/win31-performance-recheck-20261203/budget-study/deadline-replay.json)：取之前四个动作中实际采到的 heartbeat 时间序列；不代表候选实际调度。
- [镜像基线](../evidence/t491-inputs/win31-performance-recheck-20261203/budget-study/mirror-baseline.json)：九个涉及文件，对登记 XP blob 重新导出并验证 git blob hash，LF 归一化后机械 diff。机械 hunk 不是语义点位，也不是新批准。
- 事件/显示重复样本及操作级数值在文末的最终运行汇总中列出。

映射微测中位成本：无 alias **8.041 ns/对**；8 alias 未命中 **17.433 ns/对**；命中最老 alias **18.312 ns/对**；命中最新 alias **13.516 ns/对**。保留 min/max，不将不同列表场景当成同工作负载的候选 A/B。

事件独立微测：1000 万次空 InterlockedAnd，每轮 5 次；约 **10.336–10.531 ns/次**，中位 **10.380 ns/次**。包含循环/sink，未测跨核争用和替代 acquire 读，不能把该值全额计作可节省时间。

观察器限制：计数采用原子增量，明确会拖慢，计数版耗时不能用于基线速度比较。外部多字段快照不保证同一指令瞬间一致，允许相邻计数差 1 等读取时差；开始/结束标记约 10–16 ms 轮询，覆盖边界含标记 I/O 和客体 Yield 工作。计数也会改变定时/等待循环次数，因此成本投影是量级，不是固定 application 指令数乘法的精确归因。原非插桩稳定操作仍为 Win31 约 82–118 ms、Win95 约 466–617 ms，终点为窗口可见，非完整绘制。

## All tasks and concrete implementation cards

所有默认正式补丁的新增镜像点位/行数预算均为 **0/0**；适配内部实施也不得通过复制原版或链接替换规避该约束。下列“审批后”候选未获生产实施批准。用户已批准独立诊断，诊断与生产授权分开。

### S-01 / R00：基线、状态归属、可重复计数

位置：host_context、physical_mapping、c_main、nt_graph、nt_timer 的已列入口；实施为外部 fixtures、只读调用图和诊断副本。输出每个状态的权威写入者/合法转换，以及初始化、失败、重入、退出与线程来源。只统计必要计数，禁止全局逐次 I/O。
预算：生产调用次数/时间/空间变化 **0**；诊断当前 32 个 LONG 计数=128 B/进程，额外原子操作另计，不进入正式修复。验收是身份一致、重复结果、异常样本标记、临时包清理；不是“观察器运行成功”就当性能通过。

### S-02：owner 准入与退休

位置：host_context.c:thread_bind/unbind/register/dispose、thread_start.c:create_bound、lib-win32/thread/thread.c:thunk（只读核对通用机制）、session.c:dispose_reason。A 层不得新增 compat owner 知识；reservation 属 B/F 组成边界。先实现 suspended child 与 bind/count/dispose 屏障测试。只有组成层不能保证串行时才增加管理路径 pending reservation 和关闭准入，绑定转换 pending→active，创建失败归还。退出 helper 的特许准入独立处理。
预算：热内存访问新增操作 **0**；pending/close 状态约 2 个 32-bit 字段=8 B/owner，若选择锁再加其实际 sizeof，线程记录引用 O(1)。创建/销毁增加常数同步；稳态加速预算 **0 ms**。验收不遗漏未启动线程、不自锁、失败不释放活资源。依赖 S-01，镜像 0。

### S-03：映射生命周期和释放一致性

位置：physical_mapping.c:initialize/release_owner/Map/Unmap/Set。保留 alias-only 和一次翻译，确保 cleanup 去重、显式 release 后再次 cleanup 无作用。用现有 physical_mapping_test 加初始化失败、owner 地址重用、同范围更新/重叠撤销反例。
预算：状态存储不增加派生 enum；清理 O(P+A)，热访问额外校验 **0**；性能预算 **0 ms**。nt_mem/sim32 的 pointer reset 只作为单独审批候选，不能顺手修改原版。先测失败是否可达，正式 patch 改适配资源归属即可时不申请镜像变化。

### S-04：事件状态与 quick-mode 正确性

位置：外部 ccpu_event_consumers 测试、c_main 中 snapshot→quick_mode 武装、c_cpu_interrupt、HLT。构造“CPU 读空→producer 发布→CPU 设 quick”的确定性交错，以及 IF=0、回调重置位、RESET 优先级、HALT signal-before-wait。
预算：测试本身生产成本 **0**；若必须改 producer/快路，需要逐点批准。CPU-only quick_mode + pending acquire 读的正确性候选可能每快路分支多 1 次读，空间 O(1)，**净收益暂记 0，允许为负**；计数/汇编确认后才进入 A-04，不因空取多就跳过状态修复。

### S-05：显示状态清理与重入合同

位置：nt_graph mode_change_required/countdown/flush_count，gfx_updt 回调替换，vga_mode 应用。外部测试 pending→debounce→apply→flush；apply 中新 invalidation 必须不丢。保留配置维度独立性，不建立重复 phase enum。
预算：默认不删除原版 ega_tick_delay，故源级和运行收益 **0**。若确有 apply 重入，request/applied 两个 uint32 的候选为8 B，写入只在请求/应用边界，不每像素检查；须逐点审批后实施。无重入证据则不增加这两个字段。

### S-06：心跳关闭、暂停和恢复合同

用户处置（2026-12-04）：心跳 H1–H4 候选全部拒绝，不应用、不再次请求该补丁审批。[拒绝记录](../evidence/t491-s1/heartbeat-approval.md)。复现只证明受控停止合同缺口，未证明生产资源过早释放或该补丁必要性；不将其列为性能优化前置阻塞。

T491 更新：当前 TerminateHeartBeat 原函数投影在公共 handle 关闭、native tail 未退出的确定性交错下，5/5 次无效等待后提前返回。[复现证据](../evidence/t491-s1/contracts.md#heartbeat-stop-controlled-reproduction)。这是受控合同缺陷，未证明真实客体发生 UAF；所提 H1–H4 正式接入已被用户拒绝。

位置：适配层 retained handle helper、现有 event-thread shutdown fixture；接入原 nt_timer/nt_reset 属审批候选。验证公开 handle 提前关闭但线程尾部未退出、APC/失败/超时、重复 stop、未 resume、自线程终止。只有成功 join 后才能释放相关资源。
预算：1 个 retained HANDLE + 生命周期状态 O(1)/worker；x86 handle 4 B，完整结构按选型实报。每次启动最多 1 次 DuplicateHandle，退出 1 次有效 join+Close；稳态新增工作 **0**，加速预算 **0 ms**。有错误时可能等待更久，是正确性成本。HeartbeatResumes 注释/语义不等价也不能借清理擅改原版。

### D-01 / R01：内存维护与解析解耦

位置：physical_mapping.c 与 host_context.h 私有 opaque mapping 引用。owner 直接持有 mapping state；保留 translate/resolve 公共 ABI、现有一次 alias 规则；先不建新页索引，不要求镜像调用者改写。
预算：find_owner 从每次最多 R 个节点变为直接引用；本次实测 R=1，相当于每 resolve 去掉 **1 个 owner 节点遍历**，不是巨大规模因子。新增 owner 指针 x86 **4 B**，可替代原 record.owner/next 等字段时实报净值；不能事先把删除字段全计入。时间预算从普通查询成本池分配，未验证前计入0。对外合同、线程退休通过后独立提交。

### D-02 / R05：显示描述与应用职责

默认工作是提取完整数据依赖和外部差分 oracle，镜像不动。descriptor 覆盖 chain组织、stride、wrap、split、mode、plane、update/mark/scroll/paint选择；不能只比较宽高，chain4 确实影响扫描布局。
生产 describe/apply 抽取在 vga_mode/nt_graph 会扩大 diff，因此**默认不实施，提交审批草案后才有生产收益预算**。预计纯描述固定 F 字段，O(F)、候选不超过256 B栈状态的设计上限；这是资源约束，不是已测 sizeof。无法做到边界完整则保持完整原路径，不复制函数到适配层。

### D-03 / R06：事件、客体时间、显示服务边界

外部明确 time_tick/RtcTick 与 host_timer_event 中图形/idle/串并口/软驱/DEM/声音的责任，不改变现有调用次序。默认新增生产状态/调用/空间/收益均 **0**。
若需拆原版函数，审批材料逐点列入口和副作用；不把“刷新更频繁”包装成无成本。只有 D-03 合同通过，A-06 才能修改 service deadline。

### A-01：普通地址快速否定路径（当前首选算法项）

位置：physical_mapping 内部，公共 ABI 不变。在 D-01 的 owner-owned state 中，由初始化和 Set/Map/Unmap 维护 remapped-page 数与 alias 存在性；resolve 在没有 remap 时直接返回未映射，translate 的空 alias 快路已经存在，不重复申领收益。非零页计数根据旧/新槽值更新，覆盖重写相同值、普通映射恢复与部分区间。
预算：新增 remapped-page count **4 B/owner**；已有 Set 的 K 页循环增加 O(K) 常数更新；普通 resolve 页槽查询目标 **1→0/次**，owner 链表 **1→0/次**。API 调用数仍 **2N**，不虚报接口减少。使用实测查询池给 25%/50% 节省敏感性预算，具体毫秒见最终表；这不是预计净收益。跨页、owner切换、真实remap回退通过；若没有性能、计算量或其他可证明收益而仅增加分支，保留 D-01、拒绝该快路版本；时间噪声本身不否定已证明的局部收益。

### A-02 / R02：别名页索引与增量维护（降为条件项）

仅当目标真实负载出现显著 alias 搜索时实施；本次所有有效重复运行 alias扫描/命中为0，因此对这些场景**增量收益预算0 ms**。不为漂亮复杂度提前配置整张新表。
若触发：控制路径按优先级维护一次翻译后的页描述，Set 源页还要更新引用它的目的页；alias-only/表外地址走兼容路径。热查询 O(A+R)→O(1)，维护最初允许 O(KA) 并单独测切换成本。64 MiB/4 KiB=16384页，8–16 B描述替换原4 B槽，增量约64–192 KiB；额外保留原始表则另加64 KiB，不能漏算。
8 alias 场景微测约13.5–18.3 ns/对，普通约8.0；差值只说明线性搜索的机会，不是索引候选实测。审批预算镜像0；若必须改镜像调用者则停下申报。

### A-03 / R03：标量范围解析（审批后条件项）

点位：ccpusas4.c:phyR、write_word 等，分别申报。只在普通 RAM、同页、连续 backing、无MMIO副作用时合并；读写分开，不跨回调保留指针；跨页、ROM写、A20、未对齐及故障顺序回退。
预算：合格 16-bit RMW 每次解析 **4→2**，1000万次目标4000万→2000万，O(B)不变、额外 O(1) 栈空间。微测每对查询8.041 ns时，这2000万对的当前调用成本量级约 **160.8 ms**；不含优化后解析/边界分支，也不能直接套到所有真实操作。与 A-01 同池，按优化后成本重算。默认镜像预算0，未获批净收益计0。

### A-04 / R04：事件空取原子写减少（审批后条件项）

前置 S-04。点位 c_cpu_take_event 单点性能候选，保持现有消费者排序。先用合规 acquire 读判断 bit，命中再 atomic take，不清掉整个事件字；必须确认生成代码不是另一个 RMW。
预算：实测空取 E 次时，原子 RMW **E→0**，但新增/保留 E 次读取；命中 H 次多1读。复杂度仍O(E+H)、空间O(1)。机会池 E×10.380ns，按25%/50%净消除假设列毫秒；S-04 每指令新增读必须另扣。不能从99.99%为空推断99.99%CPU时间可节省。默认生产镜像增量0，获批前只做诊断。

### A-05 / R05：跳过等价显示应用（审批后条件项）

前置 S-05、D-02；只能跳过已证明完整 descriptor 等价的请求。候选点位需覆盖 invalidation 回调语义与 apply，而非仅清 mode flag。
预算：设请求 M、可证明等价 Q，应用 **M→M-Q**；真实变化和像素更新仍保留。每少一次完整640×480扫描，最多涉及307200目标像素；32-bit前端一幅1228800B，但是否真的省下一次传输需独立计数，不能直接按M乘图像大小宣称收益。当前未测Q，默认Q=0、时间收益0。用重复操作的实际 M 给测试输入边界，不能把全部 M 当可省略。
审批若不通过，保留原模式机制；不以适配层复制整套选择算法规避。

### A-06 / R06：定时相位（审批后条件项）

点位 nt_timer:TimerEventUSec 更新，前置 S-06/D-03。候选 next += (floor((now-next)/period)+1)*period，仅发1个合并service请求；处理长暂停reinit与溢出，不循环补发同一bit。
预算：O(1)算术、O(1)状态；四个已采heartbeat序列回放，旧/相位 service机会分别 **3→4、4→4、4→6、3→3**；匹配序号的机会提前 **0–116.789 ms**。这是宿主service机会，不是画面提前或净收益。可能增加service回调与绘制CPU，所有消费者回归通过后才承认收益；本轮端到端计0。不得与A-05等待收益相加。

### V-01 / R07：整体交付和停止条件

每项独立提交：源码变化按适配/镜像分列，镜像比对同一登记原版，语义点位逐个审批；不能跨点抵消。至少5对交替未插桩A/B，每个客体分别测启动/稳定操作、关闭、菜单和完整绘制终点；已有窗口可见标记不能冒充完整绘制。
预算：新增生产成本0；验证成本不计性能收益。计数下降且正确性通过但未见稳定端到端改善，可作为简化/局部收益保留并准确命名；控制路径/空间成本必须和已证明的性能或结构收益一起评审；不能只报热路径下降，也不以无整体提速自动否定结构改善。
理论整体倍数只能用测得的可消除耗时份额计算。目前没有2×证据，不将条件项全部相加制造这个数字。

## Coverage and dependencies

R00→S-01；R01→S-02/S-03/D-01；R02→A-01/A-02；R03→A-03；R04→S-04/A-04；R05→S-05/D-02/A-05；R06→S-06/D-03/A-06；R07→V-01。旧“删 ega_tick_delay”已明确取消默认实施，未遗漏为待办。

顺序：S-01…S-06 的必要合同 → D-01…D-03 的适配或外部设计 → A-01（零新增镜像） → 其余条件项逐一满足触发/审批 → V-01。不要求无收益的状态清理伪造正百分比；不允许未获批镜像候选阻塞可以独立完成的适配修复。

每个生产镜像审批材料需实际 patch、相对原版 before/after增加/删除行与语义点位、对外行为、替代方案、反例测试与回退；当前除诊断之外未应用任何候选。诊断授权不扩展为正式修复授权。

## Final run summary and cleanup

四次映射计数加四次事件/显示计数共8次有效客体运行；各自两个客体重复2次。8次均观察到一次初始化、未调用 Map/Unmap/Set，alias与remap命中为0；这只覆盖当前负载，不删兼容功能。操作级事件/显示结果如下：
|计数运行|查询对数|空取/命中|模式应用|查询成本量级 ms|空取成本量级 ms|
|---|---:|---:|---:|---:|---:|
|budget-event-win31-01|1592802|1147323/5|1|12.81|11.91|
|budget-event-win31-02|1616084|1153080/4|0|12.99|11.97|
|budget-event-win95-01|10141501|3607361/63|1|81.55|37.44|
|budget-event-win95-02|12181810|4558921/70|1|97.95|47.32|

[事件/显示完整汇总](../evidence/t491-inputs/win31-performance-recheck-20261203/budget-study/event-graphics-summary.json)。四次操作标记成功、wall observer退出0、operation watcher错误日志为空。字段快照可能相差一个正在执行的操作；空取占比很高不等于CPU时间占比。

**量化敏感性预算（不是承诺或验收门槛）：**

|成本池|按25%可消除计算|按50%可消除计算|必须扣除/注意|
|---|---:|---:|---|
|Win31普通映射|约3.20–3.25 ms|约6.40–6.50 ms|新快路分支/维护开销；A01与A03不可重复记账|
|Win95普通映射|约20.39–24.49 ms|约40.77–48.98 ms|同上；计数会改变Yield/定时工作量|
|Win31事件空取|约2.98–2.99 ms|约5.95–5.98 ms|状态正确性修复的快路读、命中额外读|
|Win95事件空取|约9.36–11.83 ms|约18.72–23.66 ms|同上，不能移除需要的原子领取|

映射单独计数版的操作成本投影为Win31约14.36 ms、Win95约62.46 ms；与额外事件插桩版本不同，说明观察开销会改变工作量。上表用于候选排序和敏感性分析，不当作无插桩应用的精确可节省时间。正式版本仍须交替A/B；不应因为无法承诺某个倍率就否定正确的小改进。

当前对象、事件和显示状态等正确性/结构任务，时间预算明确为0，纳入依据是具体结构或正确性收益；不是任务被否决。显示Q未证明、原版修改未获批，暂不将模式应用次数全额计入节省。定时回放的0–116.789 ms仅是service机会提前，保留设备成本和正确性门槛。


本轮诊断清理已完成：删除 285 个临时文件，释放约 114.61 MiB；两个源包副本、诊断二进制/对象/映射文件、完整镜像源码副本和本轮截图均移除。9 个暂存 stage、q84/wp31a guest 已确认不存在，无本轮诊断镜像进程。保留小体积脚本、源差异、原始数值、身份/哈希和 [清理回执](../evidence/t491-inputs/win31-performance-recheck-20261203/budget-study/cleanup-receipt.json)。没有写入生产源码或 O:/WINNT。

无 Map/Unmap/Set 的实际运行不能证明这些接口的并发正确性；S 阶段仍须用强制映射/别名与退出反例固定合同。诊断结果足以将别名索引降为条件项，不足以删除 EMS 支持。

### Verification boundary

本任务期间主树推进到 682fa51f6f108c1a356a27fa59c30fd369531d80。S01登记的14个已审查生产源码哈希逐一复核未变化；本轮未写这些源码。运行使用独立stage及清单身份，诊断核心从当时现有archive重新链接；未对全部archive在每次链接瞬间做冻结快照，不能声称这些诊断是最新完整主树发布的验收，也不能把计数版与旧未插桩包当严格同版性能A/B。预算限于明确列出的调用计数、微测和条件投影。

自身文件链接与 git diff --check 通过。最终全库 DocumentationGovernance 因主树并发更新的 docs/states/CURRENT.md 未满足其 active-packet 格式而失败；该文件不属于本轮改动，未修改它，也未宣称全库治理通过。后续交付正式修复时需重新通过全库检查。