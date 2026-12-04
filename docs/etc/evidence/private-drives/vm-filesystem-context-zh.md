# 多 DOS VM 文件系统上下文：NIDDB 接入核对

## 已证实的现有边界

本轮没有改变 runtime19 产品包或绑定生产 VM selector。当前产品仍使用
worker 默认 guest_drives，尚未通过真实多窗口目录隔离验收。

src/addon/insignia-386/insignia.asm 从原版 NIDDB 注册结果取得实例编号，
写入相应 VM 的 BIOS 0x4ac，并通过 VMM AddInstanceItem 管理该字节及
DOS CDS。此处不是用 CR3、窗口焦点或最近执行 VM 猜测身份。
virtual.c 的 virtual_swap_instance 从当前 guest 地址空间读取该字节，
校验编号范围和已注册槽位，再切换 master_ptrs。NIDDB 的分配、复制、
终止及 snapshot 恢复路径已经存在，不需要再建立第二套 VM 注册表。

但 bios.c 的 SWAP_INSTANCE 包装实际用于部分鼠标/设备 BOP；不能把
注释中的“设备 BOP”外推成 DEM 文件 API 已自动获得当前实例。普通
host 文件调用也不能借用此时的 master_ptrs 作为调用者身份。

## 拟采用的接入方式

1. 配置挂载仍由 compat_system_root_w()/ntvdm64.ini 唯一初始化。
   在 Windows 激活前向 NIDDB 注册一个小实例块，保存 guest_drives
   上下文指针及明确的有效状态。初始 snapshot 引用 worker 基础上下文。
2. NIDDB 创建回调收到原始模板句柄，克隆 cwd/SUBST；配置挂载表继续
   引用计数共享。不能接受 NIDDB 的浅拷贝指针作为新 VM 的拥有对象。
   当前原版复制语义来自启动 snapshot，不应擅自改成最近运行 VM。
3. 在公共 guest 文件系统上下文选择边界，CPU 同步调用先执行
   virtual_swap_instance，再读取当前槽位。每次操作重新选择；返回的
   上下文仅借用到本次同步操作结束，不能跨 host_simulate、队列或线程。
   Create/Delete/Find/Move/路径结果/设备查询全部继续使用现有 resolver。
4. VM 终止回调只回收自己的 clone。物理 slot/handle 复用后创建新 clone，
   不按旧指针或旧编号缓存。异步宿主程序若需要 guest 路径，必须在其
   已验证的 VM 请求上下文中完成路径捕获或持有明确的生命周期引用。
5. 正常 Windows 退出由 NIDDB 回收 VM 块并恢复 snapshot；最终 worker
   清理先阻止新调用、退休生产者和实例，再注销 NIDDB 块，最后释放基础
   映射。NIDDB_Deallocate_Instance_Data 在 Windows active 时拒绝执行，
   也不代调用者释放初始块中嵌套的指针，不能把它当万能 cleanup。

## 生产接入前必须解决的边界

- CPU 所有权：公共接口不能让后台线程读取或切换 NIDDB master_ptrs。
  需要明确 CPU 线程登记、同步调用约束以及其他生产者的显式上下文路径。
  当前 compat_host_context 的线程计数不是当前 VM 身份。
- 创建失败：NIDDB create callback 返回 void；克隆失败时不能返回 NULL
  让公共 API 误判为“无配置”并使用宿主路径。需要明确失败状态及现有
  worker 终止/错误返回机制，再做故障注入。不能用共享模板指针顶替失败。
- 退出顺序：当前 worker_cleanup 在 original host 停止生产者之后执行，
  但尚未核实所有非正常出口均已清空 NIDDB。不得在 VM 仍可运行时释放
  基础上下文或盲目调用全局 NIDDB reset，影响其他设备的实例块。
- guest CDS、宿主 cwd 影子及原版 DOS/WOW 路径生产的一致性必须通过
  实际 Win3.1/Win95 两窗口切换验证；NIDDB 内部对象测试不能替代它。

## 当前对象契约实测

build-niddb-drives.cmd 使用 MSVC x86 /MT，将现有产品选中的
build/.ninja/msvc-x86-release/worker/obj/bios/virtual.obj 与真实
映射核心链接；不复制 NIDDB 算法。复用项目自有 niddb_object_contract
的寄存器/BIOS 字节边界桩。本轮只为其 ExitProcess 前置声明添加
Windows SDK 已加载时的守卫，独立 fixture 的声明行为不变。

自编 niddb-drive-context.c 的创建/终止回调实际克隆和释放映射上下文。
受控 system VM A 使用 C:/one、Z->C:/one，VM B 使用 C:/two、Z->C:/two；
各通过相同 Z:/relative.txt 读回自己的 A/B 内容。终止 B 后 A 仍正确；
复用 B 槽位的新 VM 恢复模板根目录且没有旧 SUBST。System_Exit 触发
三个终止回调并恢复原始 snapshot，宿主 Z 始终不存在。

最终正对照退出 0：
NIDDB_MAPPING_CONTEXTS two-vm-cwd=PASS two-vm-SUBST=PASS reuse-reset=PASS
callbacks=3 host-Z-absent=PASS。

同一二进制 --omit-swap 故意省略选择前的 virtual_swap_instance，
在 B 后读取 A 的阶段失败并返回 1。它证明测试能识别“只在创建时绑定”
导致的上下文串用，不是普通运行通过。证据位置由
build/private-drives/boundary-audit/latest-niddb-controls.txt 指向；其中
identities.json 保存选用原版对象、源码和测试二进制哈希。

这证明现有 NIDDB 能承载上述目录/SUBST 对象生命周期，不证明真实 VMM
调度、所有 BOP 调用、非 CPU 线程、OOM、取消或 Windows 窗口已正确接入。
下一步实施必须先落实前述错误和所有权边界，不以更多模拟 VM 用例代替
实际 Windows 两 VM 验证。

## runtime20：选择失败与无映射分离

公共接口新增返回 DWORD 状态的 compat_guest_fs_select_context，以及
在生产者启动前安装、退休后移除的 selector provider。未安装 selector
时仍使用原有 worker 默认上下文。已安装 selector 返回错误时清空借用
输出，成功但返回 NULL 则转成 ERROR_INVALID_STATE。没有把 NULL 当作
失败的隐式约定，也没有为了处理此类失败引入进程异常退出。

所有 W 文件操作在选择失败时返回各自正确的失败值并保留错误码；A/OEM
分支即使发现选择错误也进入有检查的公共接口，不退回原生 API。
DOS-to-NT 转换同样在失败时清空输出并返回 FALSE。显式 host-resource
接口保持独立，不借用 guest 的上下文选择。生产 NIDDB provider 尚未
安装，因此该包的实际 Windows 测试仍为单默认上下文回归。

错误注入测试：ERROR_NOT_READY、ERROR_NOT_ENOUGH_MEMORY 和
ERROR_ACCESS_DENIED 均通过文件、目录、属性、移动、枚举、路径结果、
临时文件、卷/设备查询、SUBST 和 NT 转换边界正确返回；原生打开
provider 调用数为 0。成功但 NULL 的 provider 被拒绝；恢复有效上下文
后路径查询成功；显式 host-resource 调用仍进入其 provider。
日志中的 OOM/wrong-thread 表示注入的错误码类别，不是实际耗尽内存或
已执行的 NIDDB 线程检查。最终证据由 latest-selector-errors.txt 指向。

worker 构建及 runtime20 一致包准备退出 0。真实 DOS SUBST 回归
build/private-drives/dos-0f22ed6356814c959ddea591378dffea 通过，包括在途
宿主 Z 不存在握手、结果文本、退出 37 和 worker 退出。本批只修改
自有公共接口与测试，没有新增受保护原版源码改动。

后续 NIDDB provider 可以在 clone callback 中记录具体失败码，并由
同步 selector 返回；错误线程访问也应返回错误而不是切换 master_ptrs。
这解决了错误传播机制，但尚未证明实际 CPU 所有权检查、注册失败注入、
NIDDB 克隆失败或异常关闭路径。worker main 的准备、CPU 执行和 setjmp
退出框架在同一线程调用链上；后台生产者不能据此自动获得 guest 上下文。

同包 Win3.1 增强模式回归
build/private-drives/win31-a98081ae374249a1a8dec8f3f2703d5a 通过：
WIN31-MAP-OK，matrixExit=0，normalExit=true。环境预检、原版副本哈希
和实际包身份沿用 runner 记录。此 Win16 文件测试仍不是两 VM 接入证据。
DOS/Win31 物理运行副本和 Win31 安装副本均已核实清理。


## NIDDB selector 模块验证（尚未接入 worker）

新增自有 guest_fs_instances.c/h。begin 在 CPU 线程注册 NIDDB slot，
初始 snapshot 借用 worker base；create callback 克隆上下文并记录错误，
retire callback 只释放克隆。每次同步文件调用先检查线程，再调用
virtual_swap_instance，返回当前 slot 或其保存的错误。end 在活动
NIDDB 状态返回 ERROR_BUSY，保留全部资源；正常 System_Exit 后移除
selector 并释放 slot，不释放 caller 所有的 base。

build-niddb-selector.cmd 以 /W4 /WX 编译模块，链接当前 original
virtual.obj 和真实映射核心。只在测试模块编译时替换注册与 clone 两个
调用边界，分别模拟注册失败、第二个实例克隆失败；不是实际耗尽内存。
正常、--clone-fail、--register-fail 三组均退出 0。前两组通过自动
A/B 切换、独立 cwd/SUBST、真实 CreateThread 非 owner 拒绝、活动期间
end 拒绝、销毁后槽位复用及正常退出；克隆失败不影响 A，也不会取得
base 作为回退。注册失败未发布 selector，原默认上下文保持可用。

初次受限令牌测试正常/克隆组在创建私有 Z 时返回 183，保留失败日志；
随后以桌面令牌运行同一二进制三组通过。设备查询权限失败按现有策略
拒绝覆盖，不能把第一轮当成成功。最终目录由
build/private-drives/boundary-audit/latest-niddb-selector.txt 指向，内含
源码/对象/二进制 SHA256 和三组日志。

模块没有加入 worker 构建清单或启动调用；runtime20 身份和已有运行证据
保持不变。异常退出时 NIDDB 的活动实例退休顺序仍需解决，不能在 guest
memory 已释放后直接释放 slot，也不能未经核对调用全局 reboot 退休其他
设备 owner。本轮不是实际 Windows 两 VM 或新包 DOS 启动证据。


## runtime21：接入 worker 与最终退休边界

本轮全源码查询 NIDDB_Allocate_Instance_Data：除新增文件实例模块外，
产品调用者只有 mouse_io.c，鼠标注册的 create/terminate callback 均为
NULL。原版 NIDDB_System_Reboot 调用 deallocate_all_NIDDB、restore_snapshot，
按实例选中 slot 后退休回调，再恢复 snapshot；不需要修改原版代码。

新增 shutdown 与普通 end 分离。普通 end 仍拒绝活动 NIDDB；shutdown
仅供 CPU owner 在整个 worker 生产者停止后调用，活动时先调用原版
NIDDB_System_Reboot，再 end。worker cleanup 中此步骤位于 WOW USER
退休之后、guest memory 服务拆除之前。begin 位于映射根绑定之后、
CPU/VMM 启动之前。无配置 mask 时不安装 selector，保持原路径。
此接口会退休全 worker 的 NIDDB 实例，绝不能用于单个 DOS VM 关闭。

对象 fixture 新增 --abnormal-exit，跳过 VMM System_Exit，直接从活动
实例状态执行 worker-final shutdown，确认 NIDDB inactive、默认 base
恢复且 end 可重复调用。四组测试（normal、clone-fail、register-fail、
abnormal-exit）均退出 0。证据由 latest-niddb-shutdown.txt 指向。
它覆盖最终退休函数，不等于真实运行中强制取消已验收。

worker 目标构建和 runtime21 一致包准备均退出 0；已将模块加入实际
softpc-bindings.lib 并接入 worker。构建有既有 SDK/原版声明警告，
不宣称零警告。以下均使用 runtime21：

- DOS SUBST：dos-22d15f5f2308426cbb01185650e2e679，passed=true，
  substIsolationObserved=true，workerExitObserved=true。
- Win31 enhanced：win31-10202a0aa1124b12995af9cd087d7a01，
  WIN31-MAP-OK，正常退出，runner 退出 0。
- 无映射 DOS：dos-877bbc45e8be4682b424232db3aa6b2c，runner 退出 0。

构建启动的第一条后台命令进程已消失且日志为空，不作为成功证据；随后
前台 exec 的实际构建完成（exit 0、7 个步骤、VdmTib owner 检查 PASS）。
没有重复已经在执行的构建。最终包及对象身份保存在
boundary-audit/runtime21-identities.json。真实两 DOS VM 的交错访问、
运行中取消/强制退出、Win95、嵌套 worker 等仍未验收。


## 实际 Win31 双 DOS 窗口首轮：数据对照完成，退出未通过

新增 vm_pair.asm、prepare-vm-pair.cmd，复用现有 dos-identity Win16
控制器及其真实窗口输入机制。run-win31.ps1 新增 VmPair、FirstVm、
InstanceDriver。A/B 各将私有 Z 指向 C:/A、C:/B，写入自身角色字节，
报告 int 2F 1683 的 VM handle，等待宿主独立放行后重新读 Z:/OWN.TXT，
验证角色字节并移除自己的 Z。宿主确认两个 handle 不同，先放行 A，
要求 A.END 已出现而 B.END 尚未出现，才放行 B。END 是 DOS 程序退出
之前的完成标记，不单独证明 COMMAND 已恢复或退出码传播。

发现并纠正以前的覆盖判断：O:/w31 的 SYSTEM.INI 将 INSIGNIA.386
注释掉了。此前 runtime21 单窗口通过只证明该配置下映射与正常退出，
不能证明真实 Windows 已启用 NIDDB 实例化。

未显式加载驱动的首轮 win31-6a5434ce69284e6d9a6fbd6999bba47d
只观察到 A.RUN，最终 observer 超时，runner exit 1。这不是有效的
双 VM 隔离正/负对照，因为未达到两者同时运行的前提。

随后 win31-ae8824f915a84c558e1228359173e392 使用同一 runtime21，
显式加载 assets/release/INSIGNIA.386；来源及安装 SHA256 均为
BB964D70FC5FFBE65466E597D0180C614B75FA7A604523CF5F8BC60CB3C3613B。
这次 A.RUN/B.RUN/A.END/B.END 全部出现并归档，pairDone=true；
A 先完成而 B 未放行的断言通过，最后写出 ALL.DONE。但控制器没有
完成 Windows 正常退出，observer 超时，matrixExit=1，passed=false。
产品源码与 runtime21 没有改变。不得把数据阶段通过写成整个测试通过。

尚需定位控制器关闭 DOS 窗口/Windows 的停止位置、交换完成顺序，
并保存两个 DOS VM 的同一 worker 归属证据。当前 handle 标记和文件
内容不足以单独证明所有生命周期、窗口退出和宿主作用域均正确。


## 双 VM 退出超时定位：8.3 握手与 DOS 正常退出

后续仅修改自有测试，没有修改 runtime21 产品。控制器条件编译
PRIVATE_DRIVE_PAIR 增加阶段文件，默认其他测试的关闭路径保持原样。
阶段采样发现原协议 ALL.DONE 不符合 8.3；Win16/DOS 的名字访问截断
扩展名，宿主却创建四字符扩展名。阶段文件 .STEP 同样实际成为 .STE，
最初按 .STEP 筛选遗漏了阶段标记，不能据此断言控制器未返回 B 启动
等待。统一为 ALL.DON、PAIRn.STP、失败标记 .ERR。

诊断记录：a0be4fbc71b84d39896082ab8882a77c 保留只读 CCPU 采样；
5f262f383c52410cbdad823e56190961 保留 PAIR0/4/5/6.STE 及唯一 worker
快照。该轮接近超时时曾补写 ALL.DON，仍然失败，不作为修复成功证据；
第一次受限令牌写入被拒绝，随后桌面令牌写入，均保留记录。

从新副本运行 4483a6fe3a614886a13e027ead7d1022，8.3 握手修正后出现
PAIR1.STP，证明已读到最终握手；没有 PAIR2.STP，仍超时，范围落在
第一个窗口 PostMessage(WM_CLOSE) 后的等待。没有证据证明具体模态
提示内容，不能把它当成已观察到的对话框。

测试关闭协议改为激活各 DOS 窗口、输入 EXIT，PIF 指定 close-on-exit。
B 先完成的 win31-d59f4b8fce0b4249949224385561b661 全链通过：
A/B distinct handle 的 RUN/END、B 完成时 A 未放行、两个私有 Z 的读回、
唯一 ntvdm.exe worker（PID 3336）、PAIR0..6.STP、matrixExit=0、
normalExit=true、passed=true。保留实际 controller.exe/A.COM/B.COM，
不以生成目录中旧的原始 identity COM 代替本次见证程序。

该结果证明这个实际 Win31 双 VM 场景，不证明 Win95、强制取消、嵌套
worker 或所有文件 API。END 仍在 int21 4C 前发出；Windows 正常退出
是独立证据，尚没有逐个 COMMAND errorlevel 的独立回读。


同一最终测试的 A 先完成对照
win31-90e5461bd4ed4e50bbaaac7ceac2ffcd 也通过：pairDone=true、
firstVm=A、matrixExit=0、normalExit=true、passed=true，唯一 worker
归属由 both-vm-workers.json 记录。两种顺序均未改产品。各自
verified-identities.json 保存最终包 ntvdm.exe 与实际三个见证二进制哈希；
全部原失败目录继续保留。临时安装副本在 runner 退出后清理。


## COMMAND 返回见证暴露新的未解决失败

关闭实例驱动的控制 win31-799f2bf13497488fb9ef65111810eb64，使用
runtime21 与修正后的直接 COM 双窗口测试，A.RUN 出现，B.ERR 出现，
runner exit 1（VM B reported failure）。这说明测试能拒绝该共享状态
配置；ERR 文件为空，尚不能仅凭它断言具体失败的 DOS 调用。

为区分 COM 内 END 与真正返回 DOS 提示符，当前 PRIVATE_DRIVE_PAIR
改为输入 A.BAT/B.BAT。批处理启动角色 COM，检查 errorlevel，只有 0
才写本角色 RET=OK。宿主必须等到先完成角色的 END+RET 才放行另一个
VM；收齐两者后再做正常 EXIT。保留实际 BAT/COM/controller 二进制。

新测试 win31-1724bbdb7a4f488c9cb2e68ce28e033f（runtime21、驱动启用、
A 先放行）失败。live-return-markers.json 记录 UTC：
A.RUN 19:16:09.4008961，B.RUN 19:16:13.431312，A.GO 19:16:14.7549027，
A.END 19:16:15.8406145，B.RET 19:16:15.8858398。B.RET 内容是 OK；
当时没有 B.GO、B.END 或 A.RET。唯一 worker PID 16412。两份 BAT
归档显示各自目标确为 A.RET、B.RET，没有把 A 模板误写为 B。
宿主一直没有放行 B，最终 observer 超时，runner exit 1。

这只证明角色对应的 COMMAND 返回见证异常，不足以单独确定是 guest
批处理状态、宿主返回状态、配置前提还是本次映射接入造成。不能将此
归因于某个产品模块，也不能用此前直接 COM 的两轮通过掩盖它。新增
未放行角色 RET 的立即失败检查，避免未来只显示含糊的总超时。
下一步应建立不依赖映射/私有别名的同类 COMMAND 返回对照，以区分
基线行为和新接入的影响；此前 alias 数据阶段证据保持其原范围有效。


## 无映射批处理对照与独立 EXEC 父程序

新增 VmPair+NoMapping 控制：不写 ntvdm64.ini；子程序使用安装副本内
O:/tmp/.../drivec/A、B 的绝对路径，跳过 SUBST 创建/删除。仍启用
INSIGNIA.386，保持双窗口和批处理返回协议。该配置 mask=0，worker
不会安装文件系统实例 selector，公共包装选择无映射原生路径。

win31-35a4c06e8c744821b23d5545a5093f0c 同样失败：A.GO 后 A.END，
随后 B.RET=OK；没有 B.GO、B.END 或 A.RET。新检查立即报
Unreleased VM B has a COMMAND return marker，runner exit 1。唯一
worker PID 14476，时序见 unreleased-return-markers.json。这说明启用
配置映射/私有 SUBST/新实例 selector 不是异常出现的必要条件；该包
仍包含本工作树全部代码，因此不能声称已证明原始未修改基线有此问题，
也不能仅凭此排除全部既有适配修改。

新增 ExecParent 模式以区分 DOS EXEC 返回与批处理解释器：角色 A.COM/
B.COM 成为自编父程序，缩减自身内存后调用 INT21/4B 启动 AAPP.COM/
BAPP.COM；返回后恢复自己的段/栈，INT21/4D 同时核对退出类型和退出码
为零，才由父程序写本角色 RET=OK。子程序仍执行原来的映射/私有别名
读写及独立等待，不因容易通过而删除数据路径断言。控制器此模式输入
COM，不通过 BAT。批处理模式继续保留且仍属于失败项。

第一次父程序准备 73f613913dfd422a98deb8bc25726335 因自有测试的 NASM
条件表达式不支持 defined() 而停止，未启动 guest；改用 ifdef/ifndef，
并使用明确的标量段落大小表达式。没有修改产品或 guest 系统二进制。

A-first 映射父程序运行 win31-018a81b1b1004223bdf91738dc3c51f3 通过：
A.END/A.RET 出现后才放行 B，两个 RET 均为 OK，唯一 worker PID21604，
matrixExit=0，normalExit=true，passed=true。这缩小了批处理异常的
排查范围，但不代表 COMMAND/BAT 的返回状态问题已解决。


B-first EXEC 父程序尝试 win31-d289d519bd6740b6a1bc6f89799d26af 最终
observer 超时、runner exit 1，pairDone=false。没有 A.RUN/B.RUN、RET
或 PAIR 阶段标记，也没有达到唯一 worker 的同时运行采样点。因此不能
解释为 B 先返回的错误，更不能记录为反向顺序通过。其启动/控制器停点
尚待定位；没有依据将它归类为环境故障。A-first 成功保留，不用失败
抹除已有证据，也不用成功覆盖未达前提的这一轮。


## 父程序反向通过；UMB 与 DOS 低内存控制

为定位前次 B-first 未达 RUN 的停点，控制器新增启动 A 之前、A 输入
前后的 PAIR7/8/9.STP，EXEC 父程序在内存缩减后、EXEC 前写角色 PAR。
win31-5ad88345486944508fad0b7931bcfb8d 使用相同 runtime21、映射与
实例驱动，B-first 完整通过：A.PAR/B.PAR、两角色 END/RET、PAIR0..9，
唯一 worker PID6232，matrixExit=0、normalExit=true、passed=true。
父程序两种完成顺序现均有通过证据，但见证输入增加了阶段写入；不能
用这次通过断言此前无 RUN 的超时已定位或已修复。

只读检查原版 COMMAND 源码：tbatch.asm 为 BatchSegment 动态分配内存，
注释明确处理分配到 UMB 的情况；tbatch2.asm 使用驻留段 Batch 指针和
瞬态段 BatBuf/BatHand 读取批处理。stub.asm/init.asm 还描述 HMA 驻留
代码和对应返回分派。它们仅提供待测线索，未通过实际指令/内存现场
证实某个结构被覆盖。

新增 NoUmb 控制只在带测试所有权标记的副本将 dos=high,umb 改为
 dos=high。win31-a4c571cc9dd7499dada6b838d96973ec 的 matrix 原始输入
归档确认配置；BAT 模式仍出现 A.END 后 B.RET、没有 B.GO，立即报
Unreleased VM B has a COMMAND return marker。简单关闭 UMB 未修复，
但没有测量批处理段实际分配位置，不能扩张为所有内存假说均被排除。

进一步 LowDos 控制配置 dos=low，运行
win31-78be2c9b9d3c432a87e8482da5fecba6 的 probeStarted=false、
normalExit=false、runner exit 1；没有进入双 VM 批处理对照。不能把它
归为 HMA 假说成立/不成立，也不是有效 workaround。产品、共享安装和
原版 guest 二进制均未改动。下一步需要实际批处理/重定向状态证据，
而非以更多配置组合代替定位。


## 搜索 API 的 NIDDB 生命周期组合测试

扩展 niddb-selector.c，沿用实际 virtual.obj 和生产 guest_fs_instances.c；
仅注册/克隆边界用于故障注入，CPU/BIOS 当前实例字节是已声明的测试边界。
新增 search_current：A/B 分别以 NULL 默认搜索和 Z: 显式搜索获得 guest 名称，
再按返回名实际打开读取 A/B 字节，保证不是仅检查搜索返回值。foreign thread
必须在 SearchPath 入口返回 ACCESS_DENIED；克隆故障必须返回 NOT_ENOUGH_MEMORY，
均用宿主存在的 C:/Windows/win.ini 检查不能回退。B 退休后复用槽位的新 VM
不能搜索旧 Z: 或旧 cwd 文件；结束/最终 shutdown 后 base 仍隐藏宿主文件。

--stale-search 在 B 退休、未复用时把 BIOS 字节设为 B，再调用搜索。原版
virtual.obj 的失效实例检查进入既有测试终止边界，进程预期退出 0xc0000420，
不能到达 INVALID_RETURN_FROM_RETIRED_SLOT 标记。此检查证明该对象调用链的
拒绝行为，不证明真实 guest VM 销毁/异步取消已通过。

首轮受限执行令牌下，注册失败对照通过，其余四项在私有 Z: 建立处失败
(ERROR_ALREADY_EXISTS)，尚未执行新增搜索断言。复查 subst 原生名称查询后，
在 fixture 增加原生 QueryDosDeviceW 前置记录：同一程序在受限令牌下得到
length=0/error=5 并退出 66；桌面令牌下 length=0/error=2，正常、clone-fail、
register-fail、abnormal-exit 四项退出 0，stale-search 退出 -1073740768，
与预期匹配，汇总 failures=0。记录由 boundary-audit/latest-search-niddb.txt
指向，含每项 PID/时间/参数、源码/原版对象/EXE 哈希；先前失败保留。
这不是把受限令牌失败删除或当成映射产品缺陷，也没有为测试创建宿主 SUBST。
本次仅修改测试，runtime22 产品身份未变。真实 Windows 的新搜索行为、VM
销毁和取消路径仍需运行证据，不能由这些受控实例字节测试代替。
