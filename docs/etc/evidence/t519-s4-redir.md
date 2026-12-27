# T519 S4 P15 · Redirector 来宾探针

审计基于 `tools/build/fixtures/guest-probes.cmake` 的 22 个 guest-redir 产物、
`tools/audit/Invoke-ProductVerification.mjs` 的实际调度，以及
[T420 S20 的逐操作记录](m0-t420-s20-vdmredir-operation-matrix.md)。
原 L1 四个终端模式覆盖 VDMNETAP、VDMPASY、VDMPASW、VDMMSG，独立启动另有 VDMDLC。
RAPTEST 由 guest-remote 生成，单独核算。下表按初次审计列出其余 17 个，最终取舍见文末。

| COM | 生产行为与判据 | 当前处理 |
| --- | --- | --- |
| VDMPRDR | 等待管道、打开、查询与设置句柄、窥读、读回服务端文本、关闭 | pipe，检查服务端发送及客户机读回顺序 |
| VDMPTX | 5F36 事务收发 | transact，双端核对 PING、PONG |
| VDMPCAL | 5F37 单次调用 | call，双端核对 PING、PONG |
| VDMPTMO | 5F38、5F37 在没有服务器时均返回错误 | local，按正例构造有效 DS:SI 请求，避免误测 PSP |
| VDMMAIL | 创建、写入、查询、窥读、读取、删除邮件槽 | local，含原不支持返回 |
| VDMTRM1 | 创建槽后不显式删除即退出 | 已撤销，保留历史记录 |
| VDMTRM2 | 在同一 COMMAND 内重新创建并删除该槽 | 已撤销，保留历史记录 |
| VDMNEI | 计算机、用户、域和登录服务器查询 | local，含多缓冲区与原不支持分支 |
| VDMUSE | 5F46 本地连接表枚举 | local，保留原枚举断言 |
| VDMWKSTA | 5F44 工作站信息 | local，保留原数据断言 |
| VDMWKSS | 5F45 设置工作站，原处理器直接返回 50 | local，不修改宿主配置 |
| VDMSVC | 5F42 仅查询服务 | local，拒绝无效功能返回 |
| VDMNETB | INT 5C NCBENUM 本地枚举 | local，记录真实结果，未要求宿主配置网络适配器 |
| VDMUSI | 对指定盘符查询和删除连接，假定盘符未用 | 禁止对真实盘符执行。L0 验证缺失错误及空输出 |
| VDMUSL | 增删本机 IPC$ 连接并查询 | 禁止更改宿主连接表。L0 验证增删查及编码，缺真实连接生命周期 |
| VDMASGN | 将固定盘符映射到管理共享、查用户字、强制删除 | 禁止映射。L0 验证强制删除参数，缺来宾宏与用户字往返 |
| VDMNETA | 真实 LANA 复位和异步注册名称 | 禁止注册。现有异步队列和管道回调缺 NetBIOS 注册及其来宾中断回执 |

## 初次验证边界

- `test/integration/verify-redirector-guest.mjs` 与
  `test/integration/observation/console_terminal_observer.c` 复用同一份暂存包。
  新增三次互斥的管道服务端会话及一次十项串行会话。管道使用本机命名空间。
  每项等待各自回执与提示符，每组核验后续 MEM、COMMAND 退出和暂存包复用条件。
  原四组均保留。实测终端组数 4 → 8，含独立 DLC 的真实来宾覆盖 5 → 18。
  以调度结果、各组原始日志和 timings.json 为运行证据，不将编译计作运行。
- `test/non-mvdm/ds/netapi/rap/conversion.c` 仅替换宿主 NetAPI 边界，
  调用生产 XsNetUseGetInfo、XsNetUseAdd、XsNetUseDel。补查缺失连接时长度清零、
  输出未写、状态传递、CP932 名称和强制删除参数。枚举另见 xactsrv/server_enum_test.c。
  生产错误映射另见 redirector_netapi_provider_test.c。
- `test/mvdm-host/vdmredir/redir_async_queue_test.c` 与
  `test/compat/redirector/async_publication_test.c` 覆盖队列、确认与异步发布。
  上述四个有宿主副作用的历史探针保留源码，未列入真实执行数。
  本轮没有改变生产逻辑或扩大测试并发。

## s4p15a 管道回执

`pipe.stdout` 记录服务端连接、发送及来宾就绪均为 1，COMMAND 退出码为 1。
`pipe.raw.cells.txt` 第 11、12 行依次为 READ-RETURNED 和 VDMREDIR-TYPE-OK。
ConPTY 全屏重绘在两行之间补齐列宽，`pipe.raw` 不保留原始 CRLF。
VDMPRDR 改为在同一行先输出读取返回标记、再输出实际读到的服务端数据，
对快照及原始流均检查完整有序文本。其余探针没有跨行匹配条件。

## P15 合并边界

s4p15i 八次 ConPTY 共 26.220 秒。s4p15j 尝试单 COMMAND，
all.raw.cells.txt 记录 TERM-OWNER-EXIT-OK 后出现 TERM-CLEANUP-FAIL，
随后观察器等到超时。旧探针没有指出是重建还是删除失败，不能据此判定产品根因。
保留该现场。VDMTRM2 新增失败阶段输出。s4p15k 将前七组放入 transport，
原本地组使用独立 COMMAND，TRM1 与 TRM2 仍在同一会话按序执行，
实际出现 TERM-CLEANUP-OK。两次 ConPTY 共 15.375 秒，保留 17 个 COM、
8 次 MEM 和原管道断言。DLC 和 RAP 各另一次，原生枚举参照单计。


## P15 终止回收取舍

同一发布包的 s4mail2/local.raw.cells.txt 和 s4mail3/all.raw.cells.txt
分别记录 CCCA:0004 的 8701 和 CCC9:0004 的 8700。通过 INT 2Ah/5Ch
确定驻留段，低字节是 VrInitialized。前者先调用 REDIR 5F38h，回收后
重建成功。后者由管道打开先加载，失败在重建 5F4Dh，00B7h 表示名称已存在。

XP a2f6d7c93aa4 中 demfile.c 的管道打开可先调用 LoadVdmRedir。
vrdll.c 的首次加载触发 vrinit.c 的 VrInitialize，按当时的 CS 写偏移 4，
此时 CS 属于 DOS 内核。随后 nt_bop.c 的 REDIR 分派复用已加载的 DLL。
msctrlc.asm 的退出通知抵达 resident.asm 时，驻留标志仍为零，
跳过 SVC_RDRTERMINATE 和按 PSP 清理邮件槽的路径。原有分组隔离了首次加载顺序。
这是 XP 源码已有的行为，在本项目发布包实测，未在原版 XP 系统上复测。

生产中若先打开命名管道，再由 DOS 程序创建邮件槽且未删除即退出，
同一 worker 内后续程序可能无法重用该名称。按用户决定接受这一限制，
移除 VDMTRM1、VDMTRM2 及其构建、调度和判据，不改镜像。
VDMMAIL 继续覆盖显式删除。guest-redir 剩 20 个产物，其中 15 个共用一次
COMMAND，VDMDLC 独立，4 个有宿主副作用的探针仍不执行。

## 网络枚举

s4p15k 的原生参照和 DOS RAP 分别耗时 36.393、37.513 秒。
remote_unavailable_test.c 与 5F4Ch 经 redirector_local.c 均调用
NetServerEnum。s4p15l 原生 API 内部实测 36.312 秒，双方均返回
6118（找不到浏览服务器）。此前把参照结果编入 RAPTEST，
使两次等待串行。现由固定探针输出实际状态，与同组原生参照完成后比较，
保留返回标志、数量、失败及工作站检查。不修改网络设置，不假定固定错误码。
