# COMMAND 接入与真实 DOS 映射启动验证

## 已落实的改动

用户明确批准 COMMAND 三文件 +6/-3 补丁，并授予类似修改在 diff 点数及
总变更行数都为个位数时的持续授权。输入哈希核对后原样应用
[COMMAND 补丁](central-command-candidate.patch)。公共 A 绑定同时覆盖 TEMP
目录准备、临时文件创建/重开/删除；混合包输入与 guest 输出的 cmdconf
只显式绑定输出操作。没有配置文件专用映射算法。

runtime14 的最小 DOS 启动通过后，较完整文件操作测试失败，保留
DPROBE/RENAMED.TXT。源码核对发现 demsrch.c:990 直接经 RTL 转换后
NtOpenFile 打开目录，未进入 OEM FindFirst。宿主 C:/DPROBE 确认不存在。
这说明已经通过创建/重命名，枚举链路仍需公共 NT 路径边界；失败结果
并未被先前的 OEM fixture 通过掩盖。

按新的个位数授权，demsrch.c 和 demlfn.c 各增加一个公共绑定头，合计
2 个逻辑 diff 点、+2/-0，覆盖两文件的四处 guest DOS-to-NT 路径转换。
原版搜索、返回名拼装及文件时间处理算法保留。自有 guest_nt_path.c
首先调用同一个 guest resolver，再调用已有
OpenNtBaseDosPathNameToNtPathName_U，复用其历史 relative-result ABI
处理。它请求完整原生路径、清空历史大小的相对结果，不把宿主 cwd
目录句柄借给 guest，也不把现代 RTL 的较大结构写进历史记录。
该已有适配器位于 compat/base_classifier_path.c；没有重新复制它的结构
或导入新的外部源码。仅在选定 guest 编译单元绑定，宿主加载器不被映射。

当前 HEAD 相对原版增量为 8 文件 +20/-4，包含本任务此前已批准变更。
它不是全库镜像 census，也不代表全部盘符功能已完成。

## 构建及实测证据

command-product-build.log：完整 tools/build.cmd 退出 0。
stage-command.log：runtime14 一致包检查通过。
nt-path-build.log：后续仅受影响的 x86 ntvdm.exe 及依赖构建退出 0。
stage-nt-path.log：runtime15 一致包检查通过，其他组件来自同一未变构建缓存。
包和源码 SHA256、链接 map 哈希在 boundary-audit/runtime14-hashes.json、
runtime15-hashes.json、runtime15-source-hashes.json。
每个实际运行使用全新物理副本及组件身份，其 components.json 记录实际
UUID/哈希；测试结束通过已有清理器回收副本和进程。没有覆盖共享安装。

| 构建及用例 | 证据目录（build/private-drives 下） | 结果 |
| --- | --- | --- |
| runtime14 映射 C 最小打开/创建 | dos-f6132c0cd8424a77865b689964fe3c81 | PASS；DOS-OPEN-CREATE-OK，guest 退出 37，worker 退出已观察 |
| runtime14 映射 C 文件操作 | dos-2b2fcdaa7b30467e95b579a7cebc17d0 | FAIL；guest 退出 10，无结果文件，留下 DPROBE/RENAMED.TXT |
| runtime15 映射 C 文件操作 | dos-a04a598444d941b7847fe316da639128 | PASS；DOS-MAP-OK，guest 退出 37，worker 退出已观察 |
| runtime15 无映射对照 | dos-e9c2c22f41124973b2981c15eec8e0cf | PASS；guest 在找不到映射标记时返回预期 10，无结果文件 |
| runtime15 无效目标目录 | dos-85610c38f1494854bd09f5ce38e5a8fc | PASS；启动返回预期 1067，无 guest 结果，worker 退出已观察 |

DRVTEST.COM 是独立测试载荷，原版 guest 字节未修改。它在真实 DOS 中依次
验证：读取 C:/MARKER.TXT 内容；查询 C:/WINDOWS 必须失败；mkdir、切换 C
默认盘和目录、相对创建、重命名、FindFirst 返回 RENAMED.TXT、删除、返回
根目录、rmdir、查询空间、写结果并以 37 退出。宿主同时核对映射文件夹
中的精确结果文本。通过依据是 guest 行为与实际文件、返回值共同成立，
不是内部日志或仅观察进程结束。

退出前保存 mapped-tree.json。runtime14 最小测试及 runtime15 成功测试
均只有 MARKER.TXT、RESULT.TXT 和空 temp 目录，没有配置临时文件残留。
完整成功用例也不再残留 DPROBE。这里仅证明这些正常退出用例的清理；
取消/崩溃/所有错误路径的生命周期并未因此验收。

## 仍未完成

本轮证明了所测普通 DOS 文件链路和启动修复，不等于 Full regression。
Win95 新包、Win31 更广覆盖、多 DOS VM/WOW 目录上下文、LFN 全覆盖、SearchPath、
驱动器列表/原生设备查询、运行包所在盘被映射、嵌套 worker、宿主程序
边界及取消生命周期仍需独立证据。deMLFN 接入同一转换器不等于其每项
功能已被实际运行。此前 oem-tests 的独立 cmd-svc-probe setCF 链接问题
仍单独保留。没有共享发布、提交、推送或完整目标完成声明。

## Win3.1 增强模式补充验证

同一 runtime15 包，默认分页、386 增强模式、DosOnly=0，使用 O:/w31 的
隔离副本。原版 guest 可执行文件逐个核验哈希；只重定位副本配置。
私有桌面及 WAV/MIDI 环境预检通过。没有修改共享安装或产品源码。

| 用例 | build/private-drives 下的证据目录 | 结果 |
| --- | --- | --- |
| 首次映射测试 | win31-b5c8b0802f534cfd805b6aa3885ef9c2 | FAIL：任务和 Program Manager 已启动，随后超时，无映射结果 |
| 同包无映射启动对照 | win31-0d2a8396e08c47d1b0d08f3edaa2b299 | PASS：增强模式启动及正常退出；不宣称运行了映射文件断言 |
| 修正测试程序后的映射测试 | win31-cc8911849dc644c89c7d2ef235e2eb75 | PASS：WIN31-MAP-OK，matrixExit=0，normalExit=true |

首次测试的自编 win31_actions.inc 两处误将 _lopen 序号写为 84。
现有 win31_startup_contract.asm 的调用表明 84 是 _llseek、85 才是
_lopen；两者参数布局也不同。修正为 85 后重建测试程序，运行包未改。
因此保留首次失败，但不能将其作为产品映射故障证据。

成功用例由真实 Win16 任务读取 C:/MARKER.TXT 并核对 MAPPED，确认
宿主存在的 C:/WINDOWS/WIN.INI 打开失败，再创建 C:/W31MAP.TXT、写入
精确结果，调用 ExitWindows 正常退出。宿主同时核对结果文件以及观察器
的增强模式、Program Manager 和正常退出标记。不能只凭任务启动判通过。
本次仅覆盖这些 Win16 文件操作；不证明 LFN/WOW、多 DOS VM 或全部驱动器
接口。正常退出后临时安装及物理运行副本已回收。

## runtime16：LFN 宽字符文件入口接入

静态核对 demlfn.c 的路径生产和消费：LFN create、delete、move、属性、
枚举和短名直接使用 Win32 W API，不全部经过 OEM 层。增加统一
guest_file_bindings_w.h（仅在已审核的 guest 编译单元包含），OEM 绑定
也复用它；这些宏不实现任何路径算法。CreateFileW 进入现有公共 open
provider，仍保留 Console 处理；MoveFileW 通过同一双路径解析器调用
MoveFileExW(MOVEFILE_COPY_ALLOWED)，不允许覆盖已有目标；无映射时保留
原生 MoveFileW。文件句柄产生后的读写和关闭不再转换路径。

本批受保护源码仅 demlfn.c 增加一行 include，1 个逻辑点、+1/-0，
符合用户持续授权；不包含上一批已经应用的 NT 转换 include。
自有适配层及测试变更另计。没有导入外部源码或改原版 guest。

验证：boundary-audit/wide-build-exit.txt 为 0；stage-wide-exit.txt 为 0，
runtime16 为一致隔离包；runtime16-source-hashes.json 和
runtime16-worker-hash.json 保存本批源文件和 worker 身份。
latest-wide-boundary.txt 指向原生路径测试（退出 0，包含新增 MoveFileW
与既有 MoveFileExW 的映射内串联操作）；latest-wide-oem.txt 指向原版
OEM 映射测试及 7 项定向回归，8 项退出均为 0。
实际 DOS 用例 dos-dc8145f9089046e6b2c7505e4cdd7552 通过，精确结果
DOS-MAP-OK、guest 退出 37、worker 结束。未把定向测试冒称 oem-tests
全套通过（已有独立 cmd-svc-probe 链接缺口仍保留）。

边界清单仍有未完成项：demlfn 的 RtlGetFullPathName_U 尚使用宿主
目录语义，QueryDosDeviceW/SUBST 查询尚未映射；Win95 实际 LFN 请求、
每 VM 目录切换和所有 NT 目录枚举变体还没有本批运行证据。
因此这一批仅证明入口接入、编译及既有链路回归，不能宣布 LFN 完成。

同包 Win3.1 增强模式复测 win31-de7376ffb6a244a285b313cf72f07617 通过：
WIN31-MAP-OK，probeStarted/progmanAndMode/normalExit 均为 true，
matrixExit=0。副本安装及物理运行目录确认已清理；此结果仅延续前述
Win16 文件断言范围，不扩张为 LFN 或多 VM 验收。

## runtime17：RTL full-path 真实 DOS 对照

公共 compat_fs_RtlGetFullPathName_U 将 RTL 字节容量/返回长度适配至同一
compat_guest_full_path；只返回 guest 绝对路径，不向 guest 暴露 backing
root。有映射时使用 guest cwd，无映射时调用原生 RTL。现有 NT 路径
绑定头统一选择该入口；本批没有新增受保护原版源码修改。

原生测试逐项对照 0–63 字节容量（包含奇数字节、容量不足、成功返回、
文件名指针及边界哨兵），并验证解除绑定后的原生相对路径行为。
boundary-audit/latest-rtl-full.txt 所指测试退出 0。worker 构建及
runtime17 一致包准备均退出 0；源码、探针和 worker 哈希保存于
boundary-audit/runtime17-identities.json。

真实 DOS DRVLFN.COM：先执行已有映射标记/宿主目录遮盖检查，切换
C:/DPROBE，然后 INT 21h AX=7160h、CX=8000h（full path、不展开 SUBST）
把 WRITE.TXT 展开为 C:/DPROBE/WRITE.TXT，并逐字节含终止符比较。
随后继续普通创建/重命名/枚举/删除和正常退出测试。

| 包 | build/private-drives 下的证据 | 实际结果 |
| --- | --- | --- |
| 修复后 runtime17 | dos-c17bf1389a4846b997f07dea27a3855f | PASS，DRVLFN.COM，DOS-MAP-OK，退出 37，worker 退出已观察 |
| 修复前 runtime16，同一探针 | dos-02a5e3964de4418ab3b6622c0cb68676 | 预期负对照：路径比较失败，退出 13，无结果文件，worker 退出已观察 |

负对照 runner 按正常成功门禁退出 1，result.json 的 passed=false 原样保留；
这是测试能检测修复前问题的证据，不改写成普通运行通过。探针对 API 失败
另返回 11，不支持返回 12；本次旧包实际返回 13，明确是返回路径不匹配。
两次物理运行副本均已清理。当前真实 LFN 证据仅覆盖 7160 full-path、
不展开 SUBST 的调用；LFN 创建/枚举/删除、SUBST、Win95、多 VM 仍待验证。
旧 runtime16 Win31 结果不冒认成 runtime17 Win31 结果。

## runtime17：真实 DOS 长文件名操作与只读错误返回

仅扩展自编探针，产品源码及 runtime17 包未变。run-dos.ps1 的
-LfnFileCheck 选择 DRVLFIO.COM，保留此前 7160 路径断言，再运行：
7139 创建 Long Directory；716c 创建 Original Long Name.txt；经 DOS
句柄写入 MAPPED；7156 重命名为 Renamed Long Name.txt；7143 确认旧名
不存在、新名存在；716c 重开并读回精确内容；714e 枚举并比较完整长名，
71a1 关闭枚举；7141 删除、7143 确认文件不存在；713a 移除长目录。
随后完成原有普通 DOS 文件操作、结果文本及退出码 37 的检查。

首轮 dos-dc625bdb899541bd8e87df070dbfac2c 通过。进一步增加 7143
只读属性设置，要求 7141 删除失败且 AX=5，再恢复属性并删除；更新
探针运行 dos-d363ab95d5f84202a010ff63d64797ed 也通过。两次目录均在
build/private-drives 下。第二次 test-identities.json 保存当前探针、
测试源码及未变 runtime17 worker 哈希；首轮结果保留为未含只读步骤
的较早探针结果，不冒认覆盖新增断言。

两次均有 DOS-MAP-OK、guest 退出 37、workerExitObserved=true。
mapped-tree.json 仅剩 MARKER.TXT、RESULT.TXT、空 temp 目录，长目录
与普通 DPROBE 均已移除；物理运行副本已核实清理。错误阶段 20–28
单独编码，不能将中途退出当作完成。全部测试写入隔离映射目录，
没有调整宿主盘符，也没有修改原版 DOS/Windows。

本证据覆盖单个 DOS 会话中的上述 LFN 调用，不覆盖 Win95 环境、跨 VM
目录状态、SUBST/原生设备查询、所有 LFN flags、取消或异常退出。

## runtime18：新增盘符与配置设备查询

先只新增真实 DOS Z 盘选取、读取标记、空间查询用例，确认宿主无 Z；
runtime17 在 dos-d7fcb4fea51a419597d2c999eec4056a 通过。静态核对
PhysicalDriveTypes 是原版对真实物理盘的分类，故没有把目录映射直接
塞入物理盘表，也没有凭源代码猜测“新增盘必然无法访问”。

增加 AX=7160/CX=0 默认 SUBST 展开调用后，runtime17 在
dos-3adf12864535417d9d51ddf51c8a9e2a 返回 32：该阶段查询失败。
原因链路为 dempQuerySubst 调用宿主 QueryDosDeviceW(Z:)；宿主没有 Z，
而 guest 已配置 Z。不能以宿主存在与否判定此 guest 盘存在与否。

公共 compat_fs_QueryDosDeviceW 现在对配置字母返回同一不可变映射表
保存的 NT 原生目标（双 NUL multi-string）；无配置或非配置设备名仍
使用原生查询。NULL 名称枚举保留原生其他设备名，补入尚未出现的配置
盘符，容量不足返回错误，不静默漏项。通过现有统一 W 绑定头接入，
本批没有新增受保护原版源码改动。配置文件挂载不是 guest SUBST 别名，
返回原生 Device 目标使既有 dempQuerySubst 正确判为 NOT_SUBSTED，并保留
Z:/MARKER.TXT 的 guest 路径，不把 backing 路径作为 DOS 展开结果。

原生测试核对目标与真实目录句柄的 GetFinalPathNameByHandleW 一致、
字符数和双 NUL、容量不足、小写盘符、枚举新增盘及解除绑定后无宿主 Z。
受限令牌枚举返回 5；正常运行令牌原先 32K 容量返回 122；修正测试为
按 122 扩容后通过。另有首次 fixture 编译变量遮蔽失败，随后旧二进制
运行结果不作新查询证据；最终证据以 latest-device-query.txt 所指含
mapped-device-target-multistring-capacity-enumeration-and-host-isolation=PASS
及退出 0 的运行为准。产品查询不替调用者隐式增加输出容量。

worker build、runtime18 一致包准备退出 0。相同增强版 DRVADD.COM 在
runtime18 的 dos-7bbaf7d10f6446498939b85d527cd7cd 通过（DOS-MAP-OK，
退出 37），与上述 runtime17/32 形成前后对照。所有目录都位于
build/private-drives；宿主 Z 在测试前后不存在，三次物理副本确认清理。
boundary-audit/runtime18-identities.json 保存源码、探针及包 worker 哈希。

此处完成的是固定配置盘的查询及枚举，并非动态 SUBST 的创建/删除。
原版 DefineDosDeviceW 路径尚未改为实例私有的 guest 别名表，不能宣称
该写操作已隔离；本轮没有执行它。其他盘符/物理设备接口、多 VM、
Win95 和异常生命周期仍未完整验收。

同包 LFN 文件操作及只读错误路径回归
dos-35d080045afa46299f8425be8e5d4042 通过，仍要求完整结果文本、guest
退出 37 和 worker 退出；没有重复无关 Full。此前 runtime16 的 Windows
证据不冒认为新 runtime18 验收。

## runtime19：映射实例内的动态 DOS SUBST

原版 DEM 的 71AA 创建/删除经 DefineDosDeviceW 操作宿主设备表。本批在
既有公共 W 边界绑定 compat_fs_DefineDosDeviceW：启用映射的上下文只
接受盘符别名，创建/删除保存在 guest_drives 上下文中，不调用宿主
DefineDosDeviceW。无映射时保持原有原生行为；这不是全局系统 API 钩子。
本批未增加受保护原版源码改动。

配置挂载表仍不可变、引用计数共享；动态别名与 cwd 属于上下文私有
可变状态，受同一临界区保护。解析先保留 guest 绝对名称，再在锁内
跟随别名链到配置映射；visited 位图防止循环。双路径操作仍在同一锁
快照内解析两端。查询返回 \??\guest-target 的多字符串，复用原版
SUBST 展开算法；短路径也经过同一别名解析，不回到宿主同字母盘。
克隆复制别名和 cwd，关闭释放它们。删除别名恢复该盘的根目录记忆；
已打开文件句柄不依赖别名表项存续。

创建要求目标为可解析的存在目录，拒绝覆盖配置挂载、已有私有别名或
宿主设备名。删除只能删除本上下文的私有别名；不删除配置挂载，也不
调用宿主删除。支持普通 DOS 创建/删除及删除名称匹配；原生 RAW target
标志未支持，明确返回 ERROR_NOT_SUPPORTED，不静默转交宿主。

原生测试 latest-subst.txt：别名链到 C:/sub，跨名称文件内容一致；配置
C 删除被拒绝、重复创建/RAW 标志/错误删除目标失败；原上下文删除后
克隆仍可读同一文件，宿主对应字母从未出现。测试退出 0。
既有两实例四线程 cwd/双路径压力测试重新构建通过：每实例 256 个
配对/文件，failure=0、retired-before-close=1；它不是动态别名并发变更
或实际 DOS VM 调度的证据。

构建和 runtime19 一致包准备均退出 0。真实 DOS DRVSUB.COM 运行于
dos-e28f0344d5ff45b6a38563e1a1a1f8b9：71AA 创建 Z->C:/DPROBE，查询
返回同一 guest 目标；guest 写 SUBST.ON 后等待，宿主确认 Z 不存在才
写 SUBST.ACK 放行；随后通过 Z 写、通过 C 读回 MAPPED，删除文件及
别名，查询确认别名已不存在。substIsolationObserved=true，完整
DOS-MAP-OK、退出 37、workerExitObserved=true 同时成立。正常退出前
映射目录仅剩标记、结果及空 temp，握手文件和测试目录均清理。

同包 LFN 长文件名/属性/只读错误/枚举/删除回归
dos-d72d07ee0c7444d58782ba950b1f1256 通过。以上目录均在
build/private-drives；本次不对修复前包运行写 SUBST 的负对照，避免其
原版实现真实改变宿主盘符，负对照由私有 API 拒绝项及在途握手承担。

当前生产仍绑定 worker 默认上下文。真实多 DOS VM/WOW 调度的上下文
选择、旧 DOS SUBST 命令是否走其他接口、取消时清理、Windows 环境及
无配置的原有 SUBST 行为不属于本轮已证明范围。克隆测试不能代替这些
实际生命周期验收；没有共享发布或完整目标完成声明。
