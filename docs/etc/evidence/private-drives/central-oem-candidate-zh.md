# OEM 公共文件入口接入：待审实际补丁

本记录落实集中架构中的 OEM 文件入口接入，替换先前四处 DEM 局部接线。
[实际补丁](central-oem-candidate.patch) 尚未应用，
[输入哈希与差异计数](central-oem-candidate.json) 绑定当前四份文件。
`git apply --check` 通过只表示可应用，不是编译或运行通过。

## 精确原版范围

| 原版文件 | 相对当前工作树新增/删除 | 内容和必要性 |
| --- | --- | --- |
| mvdm-host/oemuni/file.c | +9/-0 | 加公共绑定头；create/full-path/get-cwd/set-cwd 四个入口在启用映射时进入公共层，其余文件操作复用原版 OEM 转码后绑定 W 接口。绕开宿主 PEB 目录与同目录快捷检查。 |
| mvdm-host/oemuni/process.c | +1/-0 | 同一绑定头使短名和临时名的 W 调用进入公共层；不改系统目录查询。 |
| mvdm-host/dos/dem/demmisc.c | +2/-1 | 仅 demLoadDos 的包内 NTDOS 加载明确走 host-resource 打开，不按文件名猜测 guest 访问的豁免。 |
| mvdm-host/dos/dem/demfile.c | +4/-5 | 撤回原型的 include 和四处局部替换，恢复 CreateFileOem，由公共 OEM 入口统一处理。 |

合计 +16/-6，包括四个分隔空行。它是相对当前工作树的增量，
不是全库镜像 census，也不代表相对上游新增 16 行。
四处入口之外的原版 OEM 转码和纯句柄操作保留原结构。
自有绑定头只在 OEM 两个编译单元显式包含；没有全项目强制替换。
CreateFile 的 read-attributes 重试在公共层对一次解析的路径执行。

例如 `[Drives] C=O:/drive_c`：OEM 打开、属性、重命名、枚举、删除
C:/DATA/A.TXT 都进入同一个解析器；OEM 修改 C:/DATA 只更新 guest
目录上下文。demLoadDos 已知是内部包加载，其调用点显式选择宿主资源
入口，所以不会因包实际位于被覆盖的 C 盘而改读 guest C:/.../ntdos.sys。
这不是给所有名为 ntdos.sys 的 guest 请求开旁路。

## 已准备的自有代码和证据

- guest_fs 的 A/OEM 返回路径共用一个编码适配器，返回 guest 路径。
  file-part 偏移按 Unicode 前缀重新编码计算，不在 DBCS 字节串中找反斜线。
- OEM cwd/full-path 薄适配不读取宿主 PEB，不修改宿主 cwd。
- 公共卷信息包装调用已有映射目录句柄实现。
- 显式 host-resource 与 guest open 共用底层 provider/重试机制；guest
  路径只在 guest 入口解析，失败没有调用 host-resource 重试的分支。
- oem-binding-build 在 /W4 /WX 下通过；oem-binding-b4b6b41bfd4440239d476d430d7f36db 退出 0。
  记录进程身份、输出、源码与可执行文件 SHA256。检查返回长度、小缓冲不写、
  原地转换、file-part、cwd 更新失败保留现场、宿主 cwd 不变、卷包装。
- provider 对照确认开启 C 映射时，显式内部 C:/trusted-package/ntdos.sys
  保留宿主名称；这是 provider 输入验证，尚不是实际 NTDOS 加载验收。

## 与完整方案的关系和未完成边界

这份补丁不能单独宣布整个功能完成。它收拢公共 OEM 文件操作，
但以下真实路径仍需在完整接入中解决：

- cmdredir 的 ANSI 临时文件创建/打开/删除，cmdconf 混合内部输入与 guest
  临时输出，以及 cmdenv 的 TEMP 目录选择；已有公共 API，原版尚未接线。
- SearchPathOem、每盘 `=X:` 环境状态、ProcessDeviceMap/QueryDosDevice
  和 LFN 直接 Win32/NT 的路径；不能把 OEM file.c 覆盖当成它们已覆盖。
- NT RootDirectory 的相对路径，以及宿主路径转换已提前发生的调用。
- 真正的 DOS VM/WOW 目录上下文选择、嵌套 worker 和程序启动边界。
- 包内 COMMAND 必须由 DOS 按名字打开时的 guest 可见路径提供。

这些边界已列入完整方案，不能用原生小测试或禁用映射盘来略过。
补丁应用后的首轮门禁是实际原版编译/链接 provider、无配置回归、映射
启动失败现场变化；映射成功验收仍要求完整操作和 guest Windows 场景。

## 为何仍需明确原版差异授权

[代码规则](../../../rules/CODING.md#explicit-approval-for-protected-source)
要求："Before any change, identify the exact scope, reason and diff cost
and obtain explicit owner approval." 当前状态只登记 demfile 旧补丁的具体
原版差异授权。此前的集中架构批准已用于自有公共层实现；本记录把下一批
原版接入变成可逐行查看的实际差异，不再要求批准一个没有代码的抽象方案。
未批准之前不应用此补丁，也不通过编译宏或生成源绕过该边界。


## 待授权期间的调用者与测试组成复核

[读取时的源码身份](central-oem-caller-audit.json) 绑定以下结论。
原版四文件补丁仍未应用，工作树原版变更仍只有早先的 demfile 原型。

| 调用位置 | 路径来源与接入要求 |
| --- | --- |
| demfcb.c:558、700 | FCB 文件信息、创建/打开；名字来自 guest。公共 OEM 接入应覆盖，不增加这两处业务改名。 |
| demmisc.c:237 | demLoadDos 组装的包内 NTDOS 名称；这处属于候选补丁的显式内部资源入口。 |
| wkfileio.c:1526、1546、1578、1602、1759 | WOW guest 打开/创建与重试；先 NormalizeDosPath。不能因为在宿主 WOW 内执行就当成内部资源。 |
| demfile 四处现有 compat_guest_file_create_oem | 候选恢复为公共 CreateFileOem，避免两套接线。 |

检索 src、tools/build 的显式 CreateFileOem 引用和别名，没有发现一个
把所有通用 CreateFile 调用自动变成 OEM 的宏。当前 NTVDM map 中
CreateFileOem 由 original-mvdm-host-oemuni:file.obj 提供；WOW 父导入
模板保留该导入名。这不是所有间接调用都已证明覆盖的结论。

WOW 路径还有前置/旁路行为：NormalizeDosPath 使用 DOS 当前盘，转换
本地命名管道，并保留盘相对路径；这要求正确的任务目录上下文，不能用
进程默认上下文冒充。打开失败后可能调用 TermsrvCORIniFile，先转换成
原生 NT 路径再交给宿主 DLL；其指针在 IsTerminalServer 为真且加载成功
时初始化。另有 W32Map9xSpecialPath 的路径重试。尚未验证这些条件在
当前包实际发生，不能宣称它们已造成泄漏，也不能从 OEM 打开已绑定
推断这些前置宿主操作已经受映射约束。

LFN dempLFNSetFileTime/GetFileTime 在 demlfn.c:3963/4046 调用
RtlDosPathNameToNtPathName_U，并采用返回的 RelativeName.ContainingDirectory
作为 NT RootDirectory。长名查询在 :1529 转换父目录，再于 :1582 打开。
统一 NT 接入必须在这些 guest-to-NT 转换处保存归属和完成解析；单改
最终 NtOpenFile 会拿到已按宿主 CWD 解析的句柄，时机太晚。

OEM 专项测试之前直接链接原版 file/process 对象，并未携带公共文件系统
提供者。自有 oem-tests.cmake 现已增加按需抽取的四对象测试 archive，
不改变产品或原版源绑定。首次实际构建还暴露已有 DEM 字体重试 fixture
缺少所选源码常量；已补齐 demfile.c:327-328、dosdef.h:27-29 对应测试输入、
公共桥声明及 mock open provider。随后构建暴露 cmd-temp 缺失
cmdGetTempPathConfig 依赖，以及 cmd-svc-probe 缺失 setCF。

临时文件 fixture 现显式注入目录选择依赖，断言范围仅为原版创建函数的
共享读写、继承和清理，不能证明 cmdenv 的真实 TEMP 策略。cmd-svc-probe
的独立 CPU seam 链接问题保留，不将整个 oem-tests 构建报告为通过。
日志 oem-suite-build.log、oem-suite-build2.log 保留两轮失败。

候选应用时还须处理 oemuni_dbcs_fixture.c 的 GetShortPathNameW 和
GetVolumeInformationW 显式 mock 与新绑定头的宏顺序，保持原有转码负对照。
未在待批准期间通过测试强制包含新绑定头来提前改变原版行为。


## 授权和应用更新

用户通过 annotation 900abd14-12f1-4c51-9996-c389e954d67b 明确批准。
核对四份输入 SHA256 和 patch SHA256 后，已原样应用上方实际补丁。
上面的“待授权/尚未应用”段落保留为准备过程记录，以本节为当前状态。
四文件输入均为 LF，应用保留 LF；demfile 已恢复到 HEAD，故当前镜像净差异
为其他三个文件 +12/-1。未修改授权外原版文件。

应用前选定的七项 OEM/临时文件基线运行全部退出 0；完整 oem-tests 的
cmd-svc-probe setCF 缺失仍是未关闭问题，不被七项通过覆盖。应用后需要
重新编译并验证真实公共 OEM 入口；此前通过结果不冒认覆盖新接线。
DBCS 自有 fixture 已将公共绑定头放在 mock 定义前，并显式覆盖 short-path
和 volume mock，避免新头覆盖故障注入。这只影响测试，不改产品行为。


## 应用后的编译、实际 OEM 边界和 DOS 对照

- oem-applied-build.log：已应用四文件补丁的原版对象和相关 fixture 构建退出 0。
- oem-applied-94cad63ac6024fc79ae6c1a81519a324：新增实际 OEM 边界 fixture 及七项相关回归全部退出 0。
  新测试直接链接原版 file.obj/process.obj，没有 API 重命名宏。C 映射读取
  sentinel；所有创建/删除使用宿主不存在的配置盘，防止漏接时写到宿主盘。
  两组句柄比对卷序号及 FileIndexHigh/Low，并读回内容：宿主创建后 OEM
  打开，以及 OEM 创建后宿主打开。验证 cwd/full-path/短名、只读删除负对照、
  枚举、重命名、临时名、卷信息及失败后 cwd 保留，宿主 cwd 不变。
- oem-product-build.log：tools/build.cmd 退出 0；stage-oem.log：隔离 runtime13
  的一致包检查通过。包与源码/hash、map 位于 boundary-audit/runtime13-*.json。
  当前 map 保留原版 CreateFileOem/GetCurrentDirectoryOem 提供者，并实际链接
  公共 FindFirstFileW/GetCurrentDirectoryOem 和 host-resource 打开实现。
- 无映射真实 DOS 对照 dos-2c24341a624d41ee8a08b49c181da50c 通过，
  DRVOPEN 返回预期缺标记码 10，worker 退出已观察。
- 同包映射 C 对照 dos-56c36e87c662433bab8af836b60bedbf 失败：30 秒超时，
  没有 guest RESULT.TXT。私有桌面的 timeout-live 文本记录 config.nt
  不适用于运行 MS-DOS/Windows 的错误对话框。之后清理观察到 worker 退出，
  这不是 guest 测试请求成功返回。该次未加入路径日志，不能单凭对话框
  断言唯一根因；结合此前路径证据及仍未接线的 COMMAND 生产者，下一步
  是[完整 COMMAND 生产者接入候选](central-command-candidate-zh.md)。

未测试 Win31/Win95 新包、LFN/WOW 完整路由或生命周期验收；没有共享发布、
提交、推送或任务完成声明。整个 oem-tests 的 cmd-svc-probe 缺失 setCF 仍
未修复，不把上面的 8 项通过宣称为该整个目标通过。
