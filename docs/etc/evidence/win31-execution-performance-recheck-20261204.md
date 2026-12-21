# Win3.1 / Win95 execution performance recheck — 2026-12-04

## Question and scope

用户观察为鼠标移动顺畅，但客体执行慢，Win95 更慢。本次区分输入队列、客体执行、显示刷新和前端呈现，判断旧性能任务是否仍成立，以及是否全部属于 SoftPC 不可避免的模拟成本。仅调研，不修改生产代码。

结论：软件解释执行和模拟内存访问是重要成本，但“全部不可优化”不成立。已证明内存路径有重复适配查询；真实操作中这些查询占多少时间、修复能节省多少时间尚未证明。旧提案的持续输入积压假设在本次负载下未复现；菜单延迟和客体执行成本仍值得研究。

## Inputs and method

审查时主树 HEAD 为 a61b970777525b3ab1893a0999cd93046d240e9c。固定宿主包来自 build/private-drives/win31-b66c72ff55544e16ae3f2f84dc895b67/package；每次独立暂存并记录运行身份。核心输入 ntvdm.exe SHA256 为 789EBF321223B133EF6D47DA688487A9E1D981A216079771391A92E514BD3EDF，复核未改变。PE 代码等节与固定包一致，资源节随身份盖章不同。核心输入与后来 S3 发布相同，不将整个旧固定包宣称为最新完整发布验收。

Win3.1 使用 O:/w31 的隔离副本，Standard /S，Video7 640×480×256；Win95 使用 O:/WINDOWS 隔离副本。原安装不写入。诊断程序、配置、原始输出和清理记录位于 [测量目录](t491-inputs/win31-performance-recheck-20261203/assessment.txt)。

真实操作：独立 Win16 探针等 Progman 出现后再等待客体时钟 10 秒，调用 WinExec(notepad.exe)，以 FindWindow + IsWindowVisible 为终点。客体记录时钟、返回值及 HWND；独立宿主 QPC 观察开始/结束文件出现的区间。区间包含标记 I/O，轮询约 16 毫秒，不等于纯 WinExec 用时、全部控件绘制或物理输入到屏幕时延。Win31 客体时钟粒度约 55 毫秒，不能替代宿主计时。

两套记事本分别是 32736 字节 NE 与 34816 字节 PE，不是相同应用二进制或相同工作量；Win95 欢迎窗口还存在。因此不能从本表推出全系统速度倍率。

## Repeated real-operation results

| 场景 | 次数 | 每次宿主观测区间（毫秒） |
| --- | ---: | --- |
| Win3.1 稳定后启动记事本，含周期截图 | 3 | 82.259–114.906；85.630–117.854；85.028–116.254 |
| Win95 稳定后启动记事本，含周期截图 | 3 | 588.403–616.981；481.868–516.320；466.464–499.651 |
| Win3.1 去掉截图读取 | 2 | 82.826–117.911；83.110–116.208 |
| Win95 去掉截图读取 | 2 | 465.070–499.466；466.842–501.914 |

全部有效样本 WinExec 成功、HWND 非零、宿主观察器退出 0。四次无截图对照没有 BMP 输出。仍保留生命周期检查、文件标记和低频 CPU 采样，不是彻底关闭一切观察。结果支持“截图不是本次差异的主因”，不足以量出几毫秒的截图净成本。

Win95 启动竞争期另三次客体时钟为 1215/1599/1763 毫秒；未做独立宿主墙钟校准，不能与上表严格求差。9 字符探针名及标记名导致的两个无效尝试保留，不计为性能超时样本。

结果可复算：[稳定操作](t491-inputs/win31-performance-recheck-20261203/settled-app-summary.json)、[观察器对照](t491-inputs/win31-performance-recheck-20261203/observer-controls-summary.json)、[应用身份](t491-inputs/win31-performance-recheck-20261203/notepad-image-comparison.json)。

## Software execution and absolute work

当前 CCPU 是 C 指令解释路径。本次没有证据支持将它称为 JIT。

| 测量 | 结果 | 可得出的结论 |
| --- | --- | --- |
| 1 亿次寄存器 INC/DEC/JNZ，300000002 条客体指令 | 5 次 7.594–8.015 秒，中位 7.625 秒，约 39.34 M 指令/秒 | 此特定指令组合的吞吐，不是 MHz 或 Win95 平均指令吞吐 |
| 换为 16 位内存 INC，其余循环相同 | 3 对交替测量耗时为寄存器版的 1.72–1.77 倍 | 包含解码、地址、段/页检查及读改写成本，不是纯 DRAM 延迟 |
| 1000 万次内存 INC 的独立计数版本 | translate 4000 万次、resolve 4000 万次，结果正确 | 每次 16 位读改写有 4 对映射查询；查询可能未命中，不能称为 4000 万次真实映射 |
| 约 37 秒桌面采样 | Win31 worker 约 96.2% 单核、前端约 0.13%；Win95 worker 约 89.3%、前端约 0.55% | 大量工作在 worker；CPU 占用不等于有效客体工作或系统速度 |

原生 PC 采样多次落在解释器、phyR、地址/段检查、TLS、映射和事件路径。暂停线程采样有扰动，最近符号分类亦有范围限制，不能拿样本比例当精确 CPU 成本比例。

证据：[当前吞吐](t491-inputs/win31-performance-recheck-20261203/current-throughput-summary.json)、[配对测试](t491-inputs/win31-performance-recheck-20261203/paired-throughput-summary.json)、[PC 对照](t491-inputs/win31-performance-recheck-20261203/desktop-pc-comparison.json)、[CPU 对照](t491-inputs/win31-performance-recheck-20261203/desktop-profile-cpu-summary.json)。

## Input and display are separate costs

连续移动 3 次、每次 64 事件，实际约 60–66 Hz；每次全部消费且队列排空，采样高水 0/1/0。使用测试注入入口，绕过物理鼠标和 WM_INPUT，不代表所有输入频率。该结果与用户的鼠标流畅体感相符。

菜单点击首个前端像素变化约 220–401 毫秒；输入通常数十毫秒内消费，VGA 写入亦早开始；源 DIB 很晚才改变，随后前端很快更新。不是全部控件完成时间。SR4 chain4 0E→06 普通绘制操作确实触发模式失效，此函数与核对的 XP 原版一致；模式处理还负责 stride/wrap/绘制回调，不能直接删掉失效标志。心跳观测约 49–67 毫秒，部分 graphics deadline 更新间隔约 100–118 毫秒，模式等待与刷新门槛叠加。完整调用链硬件断点实验存在一次 detach error=5，已清理；只作调用关系证据，不作干净时延样本。

历史 primitive 等待约 31 毫秒，当前重复约 20.3 毫秒；这是跨日期的底层等待变化，不能换算成 Win3.1 整体提速百分比。旧提案引用的 worker 测量入口已退役，基线口径应更新。

## Prioritized follow-up and source evidence

1. **P1：普通 RAM 标量访问的重复适配查询。** [ccpusas4.c](../../../src/mvdm-host/softpc.new/base/ccpu386/ccpusas4.c) 的 phyR 逐字节取地址，write_word 两次取地址，c_GetPhyAdd 每次进入 translate/resolve；[physical_mapping.c](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/physical_mapping.c) 管理别名和 owner 映射。先测真实操作中的调用占比，再试同一访问范围一次解析。空 alias 快路已经存在，不能作为新修复；当前上下文 TLS 也不是全表校验。边界须覆盖跨页/别名、A20、MMIO、未对齐、映射更新和退出生命周期。证伪条件：真实操作占比很小，或正确性维护抵消收益。
2. **P1：显示模式失效与刷新节拍。** [nt_graph.c](../../../src/mvdm-host/softpc.new/host/src/nt_graph.c) nt_graphics_tick、[nt_timer.c](../../../src/mvdm-host/softpc.new/host/src/nt_timer.c) Win32_host_timer、[vga_mode.c](../../../src/mvdm-host/softpc.new/base/video/vga_mode.c) choose_display_mode。研究把 CPU 访问映射变化与有效扫描显示配置变化分离；另评估 deadline 与心跳量化。必须保持视频模式切换和客体时间正确性，不能简单加速所有时钟。以源 DIB 和完整绘制终点验证。
3. **P2：Win95 真实操作的指令与内存成本归因。** 区分更多客体工作、保护模式/分页成本、设备 I/O 与适配重复计算。当前没有原生硬件同口径对照，也没有全系统客体指令数，尚不能分配“不可避免”和“可优化”的百分比。
4. **P2：事件慢路原子操作。** [c_main.c](../../../src/mvdm-host/softpc.new/base/ccpu386/c_main.c) take_event 等存在原子清位路径，但 quick_mode 可跳过慢路；不能声称每条指令都执行全部原子操作。先计空取次数和慢路进入率，再考虑快照合并，保留并发生产、IRQ 顺序和不丢唤醒语义。
5. **P3：前端持续大面积绘制。** 当前低 CPU 与菜单观测不支持把它列为首要瓶颈，但未覆盖所有高刷新/全屏负载。

## Complexity, space, observer cost

固定 N 指令循环 O(N)，客体工作状态 O(1)，微基准 SAS 分配 2 MiB。普通 B 字节映射路径最坏约 O(B×(A+R))，A 为 alias 数、R 为 owner 数，页槽查询 O(1)；典型 R 很小。范围解析候选可能做到 O(A+R+B)，对 2/4 字节标量主要是常数收益，未实现或验证。现有映射空间随页、别名与 owner 数增长；缓存 owner 引用还需生命周期保证。

全图复制 O(P)，640×480×32 单幅 1228800 字节，两缓冲 2457600 字节。dirty_total=1000000 是全刷新哨兵，绝不是百万次计算。老的全局统计器在微测中约增加 7–14 倍成本，不用于真实性能收益比较。原生 PC 采样有暂停扰动；独立计数版只报次数，不报优化耗时。

## Disposition and limitations

本轮完成现状量化与候选整改排序，没有实施生产优化，没有证明任何整体 2× 收益。不能关闭所有性能问题，也不应继续把鼠标积压当成既定根因。建议将旧任务重定界为“客体执行成本与显示刷新等待治理”。

实测结束，四次观察器对照退出成功，q84/wp31a 隔离客体目录已清除。保留的主要限制为：未测物理 input-to-photon、未测全部控件完成、真实应用不同、未量出可消除成本比例。后续修复应单独 A/B 验证实际操作、绝对调用量和正确性，不能把微基准调用减少宣传为系统同倍率提速。
