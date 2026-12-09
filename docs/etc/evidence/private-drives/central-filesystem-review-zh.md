# 目录盘符映射：现有实现复审与统一文件系统边界方案

> 当前优先规则（用户 2026-12-02 明确纠正）：映射只改变 guest 视图。
> 不自动提供 COMMAND/NTDOS 等运行文件，不重写 SHELL 补偿，不绕过映射访问
> 被遮蔽的宿主文件。下文 runtime24–26 启动媒体方案及其回收研究均已撤销，
> 仅保留历史证据；当前撤销及验证见文末。没有增加服务端媒体回收器。

## 结论与审计范围

本节及随后各节按调查时间保留。这里的“四个 DEM 调用”“未完成原型”等
描述属于最初审计现场，不是当前实现状态；当前状态以 CURRENT.md 和文末
收口核对为准。历史建议中与文首用户纠正冲突的部分不再实施。

用户要求停止逐点修补，重新审计已有实现。此前的 cmdconf.c +5/-4
候选补丁不再是下一步实施方案；不请求用户批准它来代替整体设计。
现有 demfile 接入保留为未完成原型，不作为最终边界。

当前已存在 compat_guest_drives_resolve 公共解析函数，但只有四个 DEM
CreateFileOem 调用接入生产，其他接口没有统一接入。问题不是完全没有
映射函数，而是没有建立完整、可审计的 guest 文件系统入口和路径归属。
config 临时文件的失败是这一结构缺陷的证据；新增 config 专用函数能补
一个失败，但不能证明架构完整。把临时文件放在第一个映射盘根目录也引入
无关的存储策略，不能作为最终默认设计。

本次检查当前新增映射模块、worker 初始化/销毁、NTSRV 残留构建、OEM
公共包装、DEM/LFN/盘查询、WOW 文件路径和现有 NT/Console facade。
build/private-drives/boundary-audit/path-api-inventory.json 保存静态搜索结果：
指定目录 57 个文件中 288 个词法命中（含声明、注释、宿主访问）。它不是
288 个必改点，也不是完整可达调用图；间接调用、导入绑定和所有配置的
实际选用仍必须由编译/链接清单复核。本次没有新的运行时通过结论。

## 现有实现逐项处置

| 实现 | 观察 | 处置 |
| --- | --- | --- |
| ntsrv-exe/drives/private_drives.c | 独立 INI 解析和进程设备映射；attach 已无生产调用，但仍编译，watch 清理字段仍在 | 从最终生产构建移除；保留实验源码/记录作为历史证据，不能有两套配置权威 |
| ntvdm-exe/drives/current_directory.c | 针对旧进程映射重绑宿主 CWD；仍在 archive 清单，当前 startup 不调用 | 从生产组成移除 |
| ntvdm-exe/drives/host_resources.c | 为旧进程映射提前准备音频资源 | 不再作为盘映射设计的一部分；保留失败证据 |
| compat/guest_drives.c | 已有统一映射表、解析、双路径快照、短路径、独立实例 | 保留核心算法并调整状态边界；不是全部重写 |
| compat/guest_files.c | 已有 create/delete/rename/属性/目录/枚举/卷适配 | 作为公共文件系统操作层基础；补齐语义和实际入口绑定 |
| compat/guest_oem.c | 单例绑定、OEM create 桥和新 config 专用接口 | 编码适配与业务策略拆开；取消配置文件专用路径规则，不扩散更多特例 |
| demfile.c | 四处 CreateFileOem 被替换，其余仍旧路径 | 最终改为公共 OEM/系统 API 入口统一接入，撤回重复的四处局部接线需纳入明确最终差异 |
| worker startup/cleanup | 连接退出监视后初始化；生产者退出后释放 | 保留生命周期原则；补入 DOS VM/WOW 路径上下文，不能用宿主焦点决定上下文 |
| 原生测试 | 解析/适配算法和负对照有价值 | 保留；不得把它们当 guest DOS/Windows 完成证据 |

### 其他明确的覆盖风险

- guest_oem 新桥直接调用宿主 CreateFileW。现有 conapi.h/console_services.c
  的 MvdmCreateFileW 对 CONIN$/CONOUT$ 有项目自己的端点处理，当前新桥
  未调用它。已通过 NUL 测试不能证明 Console/管道语义被保留；统一入口
  必须先分类文件/设备并保留端点服务，不能将所有名字当磁盘文件。
- demCheckPath 使用目录后缀 NUL 检查路径；单纯识别 NUL 后绕过映射不能
  证明目录存在性检查正确。需要明确的 guest 目录验证，不可依赖现代
  宿主对 DOS 设备名的偶然行为。
- 当前实例初始化只见于 mvdm_standalone_worker。WOW 的独立 worker/加载
  路径尚未建立相同绑定证据，不能从 DOS 的原生测试外推。
- 原型的 close 契约要求调用者先停止所有使用者；当前 native 测试只证明
  join-before-close。取消、在途句柄和跨 VM cwd 仍需正式上下文与寿命设计。

## 为什么不能只改一个 CreateFile

| 真实路径 | 当前源码证据 | 集中点应承担的职责 |
| --- | --- | --- |
| OEM 文件 API | mvdm-host/oemuni/file.c、path.c 等 | A/OEM 到 Unicode 的薄适配，统一交给 guest_fs |
| LFN 直接调用 | demlfn.c 的 FindFirstFileW、NtOpenFile、QueryDosDeviceW | 统一 Win32/NT 文件入口；不能依赖 OEM 层覆盖 |
| 盘符状态 | demgset.c 的 ProcessDeviceMap；demdasd.c 的 GetLogicalDrives | 从同一个映射表生成 guest 盘状态；不是文件名字符串替换 |
| WOW 文件调用 | wow32/wkfileio.c 的 CreateFileOem 和 FindFirstFile | 绑定同一文件系统语义，保留对应任务目录状态 |
| 宿主内部载入 | demmisc.c 的 CreateFileOem 加载 ntdos.sys；WOW 内部映像加载 | 明确使用宿主包资源入口，不能因为调用 OEM 就被当成 guest 文件 |
| 启动配置跨边界 | cmdconf/cmdredir 写宿主临时文件，再把名称给 DOS | 生产者和消费者都使用同一 guest-visible 文件契约 |
| 已有 Console facade | conapi.h、console_services.c 仅特殊处理 CONIN$/CONOUT$ | 可复用 ABI 绑定经验；不是完整文件系统入口 |
| 已有 NT facade | ntioapi_facade.c 的 opennt_NtOpenFile/CreateFile | 可用于收口直接 NT 调用；目前仅转发宿主 NT API |

宿主 kernel32 内部调用 ntdll，不会自动经过本项目 opennt_NtOpenFile。
因此只改 NT facade 也覆盖不了全部 Win32 调用。反之只改 Win32 CreateFile
也覆盖不了属性、删除、盘查询、NT 直接打开和带目标名的重命名。
ReadFile/WriteFile/Seek 等纯句柄操作不再解析盘符：打开得到正确句柄后，
无需在每次读写重复改路径。

## 推荐的集中架构

统一的是 guest 文件系统，而不是把整个 Windows 宿主进程的命名空间改掉。

```text
DOS / Win3.x增强模式 / Win95 / WOW 的文件请求
宿主代 guest 生成并交给 guest 使用的文件
             |
      编码与 ABI 薄适配（OEM / A / W / NT）
             |
      guest_fs 操作层（同一实例映射表）
      open / attrs / find / move / cwd / drives / temp
             |
      唯一 resolve_guest_path + resolve_pair
             |
      宿主 Win32 / NT 文件 API

宿主音频、DLL、字体、注册表和运行包资源
             |
      明确 host_internal / package_resource 入口
             |
      宿主原路径（不经过 guest 映射）
```

原则：同一个 guest 路径无论由 DOS 发起，还是由宿主代 DOS 操作，都走同一
解析规则。宿主代码运行在哪里不是路径归属判据。路径来源/契约才是判据。
禁止按文件名 COMMAND.COM/CONFIG.NT、目录前缀、线程 ID 或 IsFirstCall
猜测“内部访问”并绕过映射；不允许映射失败后重试原宿主盘。

建议接口形状（设计示意，不是已完成 API）：

```c
resolve_guest_path(fs, path_context, guest_name, &resolved);
guest_fs_open(fs, path_context, guest_name, options, &file);
guest_fs_rename(fs, path_context, old_name, new_name, flags);
guest_fs_create_temp(fs, path_context, guest_temp_dir, &file, &guest_name);
package_resource_open(package, resource_id, &file); /* 不接受任意 guest 路径 */
```

- fs 拥有一次解析的只读映射配置；INI 仍从 compat_system_root_w() 读取。
- path_context 明确记录默认盘和每盘目录。现有单个 worker cwd 不能直接
  推广为多个 DOS VM/WOW 任务的共享目录权威，需沿现有 CDS/TDB 切换边界接入。
- resolved 保存 guest 规范路径及宿主定位信息。双名称操作取同一上下文快照。
- 内部宿主路径不能再作为裸字符串回灌 guest 入口，避免二次映射。
- NT RootDirectory 相对名字须基于已登记 guest 目录句柄解析；不能把
  任意宿主句柄当作 guest root。重命名的目标名称也要经统一解析。
- 返回路径必须保留 guest 语义。例如 C、D 都映射同一目录，不能靠反向
  匹配宿主前缀猜测原盘符；保存操作/句柄来源信息。
- 当前只支持部分路径形式的限制必须在公共层明确。UNC、设备、卷名、
  raw-volume、DOS SUBST/驱动器查询不能静默泄露被覆盖的宿主盘。
- 目录映射不自动等于安全沙箱；junction/symlink 行为须定义并测试，不能
  声称任何宿主文件都不可达。当前要求至少保证被覆盖盘符的普通 guest
  路径、查询和失败处理不再回到原宿主同名盘。

## 集中接入，避免每个业务点手工改名

先列出编译单元和调用的语义类别，按经过审计的源码集合统一绑定到 guest
文件 API。可复用现有项目自有头文件/API facade 与构建绑定机制，但不能
对全项目或宿主 DLL 强制宏替换。

实施顺序：

1. 形成 API 覆盖表：OEM、Win32 A/W、NT object attributes、CWD、盘查询、
   返回路径、纯句柄操作；每类记录调用者、实际 provider 和例外。
2. OEM 公共包装统一接入，不保留四个 DEM 局部替换与 OEM 再次映射的双层。
3. 直接 Win32/NT 的 guest 文件集合绑定同一公共层；混合宿主/guest 的
   文件在语义边界显式拆开。允许少量边界修改，但它们不能各自实现映射。
4. 原版镜像只做必要接线；最终给出一份整体原版差异清单和具体理由，
   不再每碰到一个失败就申请一个孤立补丁。构建强制头文件也属于真实
   行为改变，必须计入审批范围，不能用它规避源码保护。
5. 增加静态/编译后覆盖门禁：guest 作用域中未分类的原生路径 API、
   未登记直接 NT 路径、重复映射，以及宿主内部访问进入 guest 层均需处理。
   门禁以实际编译/链接 provider 为依据，不能只数正则命中。

这样可以集中规则与接口，而不能诚实地承诺只改一个函数或几行代码。
目前已证实存在多个入口以及混合语义；修改规模需由覆盖表决定。

## 临时配置应该如何处理

撤下“先改 cmdconf 四处就算下一步方案”的思路。启动临时配置属于
host-produced/guest-consumed 文件，必须在 guest-visible 文件操作层创建，
用返回句柄写入，把返回 guest 名称交给 DOS；短名和删除走相同文件系统。
这与其他需要被 guest 再打开的临时文件是一类契约，不是 CONFIG 特例。

例：若 guest TEMP 为 C:/TEMP，C 映射 O:/drive_c，则创建位置应为
O:/drive_c/TEMP/唯一名，DOS 获得 C:/TEMP/唯一名。是否建立 guest TEMP
目录应遵从统一启动/临时目录策略；不可偷偷改用“第一个映射盘根目录”。
只供宿主使用的音频/渲染 scratch 仍是宿主文件，不应写进映射盘。

运行包本身位于被覆盖盘时，内部 ntdos/COMMAND 载入同样要明确：宿主
受信加载走 package_resource；若某步骤必须由 DOS 按名字打开，就必须
设计并验证 guest 可见的包文件提供方式，不能凭“内部加载”标签自动
豁免任意 guest 路径。这是最终实现必须解决的项，目前尚未证明可用，
不得靠拒绝映射运行包盘符宣布任意盘符映射完成。

## 验收与推进约束

- 同一 guest 路径分别由 guest 打开和 host-for-guest 生成/查询/删除，
  验证实际文件身份一致，不只比字符串或看日志。
- 覆盖 DOS SFN/FCB/LFN、WOW、Win3.x增强/Win95 的实际文件链路。
- 属性/目录/通配枚举/重命名/短名/返回路径/盘类型容量一起核对。
- 无配置、配置缺失、目标消失、只读、重名、旧事件/句柄回收及不同实例隔离。
- 不同 DOS VM 的 cwd 切换不能污染另一 VM；宿主 cwd 不被 guest 操作改变。
- 开启 C 映射后，宿主音频资源和已验收 WAV/MIDI 路径保持正常。
- 运行包所在盘被映射、嵌套 worker、宿主文本程序路径/stdio 交接都需真实证据。
- 正常退出、取消、启动中途失败的临时文件和引用清理必须可观测。
- 无映射回归及最终一致包验证、交付要求继续有效。

现阶段交付是复审结论和重构方案，不是映射功能验收。当前代码可以复用
核心解析算法和测试，不能原样宣称完整。下一步先完成全入口 provider
覆盖表和混合边界设计，再实施公共收口；不继续堆叠 config 专用补丁。


## 当前 SearchPath 缺口的实测与接入约束

runtime21 后的覆盖复查发现 guest_oem_bindings.h 引入的 W 绑定未包含
SearchPathW。选中的 obj/oemuni/process.obj 的 dumpbin 符号仍为
__imp__SearchPathW@24，同时导出 _SearchPathOem@24；证据在
build/private-drives/boundary-audit/search-imports.log。这是具体 OEM
对象的原生依赖，不是从全产品导入表猜测调用者。

新增自有 search-binding-gap.c，直接编译当前同一 guest W 绑定头及
真实映射核心。C 指向新的空测试目录，不改宿主 C。结果：

- GetFileAttributesW(C:/Windows/win.ini) 经绑定返回 INVALID（error=3），
  SearchPathW(C:/Windows, win.ini) 返回长度 18 和 C:/Windows/win.ini。
- 通过绑定创建仅在映射根存在的唯一 DRVSEARCH-<pid>.EXE 空文件，属性
  返回 0x20；SearchPathW(C:/, 同名文件) 却返回 0。该文件从未执行。

日志标记 CONFIRMED_GAP，exit 0 只表示缺口复现，绝不是产品通过。
最终目录由 latest-search-gap.txt 指向，含源码/绑定头/见证 exe 哈希。
首轮只含宿主隐藏文件检查，后来增加相反方向并保留两轮证据。
这是当前绑定层运行证据；没有把它冒称完整 PIF guest 启动测试。

调用语义复查：cmdpif.c 用 SearchPathOem(".",StartFile) 后再尝试 NULL
搜索列表，属于 guest 程序名；OEM process.c 通过两次 SearchPathW 查询
容量及实际结果。config.c 的另一个 OEM 搜索在 JAPAN 条件分支，不能
仅凭文本命中认为当前选中。cmdkeyb.c 的 SearchPathA 来自宿主注册的
备用键盘数据文件列表，须保持明确资源来源。WOW wshell.c 的原生搜索
接收命令行并跨入宿主执行边界，需与 WOW 任务目录/宿主启动契约一起
接入，不能把全产品 SearchPath 宏替换当作完成。

中央实现要求（整体未完成；分项进度见后续记录）：

1. 在 guest_files 层提供显式 context 的 search 操作，guest_fs 仅负责
   选择/校验当前上下文及 Win32 返回值适配。OEM 原包装继续负责编码，
   不再添加 PIF 专用映射算法。
2. 显式分号列表中的每一项、带路径的 filename、扩展名补齐，都构造
   guest 候选名，再交给现有 resolver/属性接口；保留命中候选的 guest
   名称，不将宿主 SearchPath 结果反向猜测成 guest 名。
3. NULL 列表必须明确默认搜索目录和环境的所有权，使用同一实例 cwd。
   应核对当前原生默认搜索顺序及进程搜索模式后再接线，不能漏做此
   分支、悄悄回退原生 SearchPath，或只修显式列表便声称 PIF 已完成。
4. 单次调用内固定上下文/目录快照；处理长度、容量含 NUL、file_part、
   扩展名、目录排除、多项顺序、错误返回和原始输入/输出重叠约定。
5. 接线前验证映射命中、隐藏宿主、同名优先级、映射目标消失、默认
   路径、容量探询和 OEM DBCS；再验证真实 PIF 启动。无配置保留原生
   ABI 行为。选择失败/映射失败不得变成宿主同名盘重试。

此次没有修改产品搜索行为；这个已证实的缺口仍使完整目标不成立。


## 显式搜索列表核心已实现，默认列表与产品接线未完成

新增自有 compat_guest_search_path_list，位于 guest_files.c；公开声明在
其现有头文件。它接受显式 context 和非 NULL 搜索列表，克隆一次目录/
别名快照，按列表顺序构造 guest 候选，通过同一 drives_resolve 定位，
使用解析出的 backing path 查询属性。返回命中候选的 guest 名称和
file_part，不反向猜测 host 前缀。带路径的 filename 不使用搜索目录，
扩展名只补到无点的最后一段；C: 列表项保留该盘 cwd 语义。目录不是
文件候选。NULL 列表明确拒绝，此低层函数没有原生 default fallback。
当前显式空列表项按 guest cwd 解释；与完整原生 SearchPath 的特殊列表
语法/默认策略一致性仍需在适配层接线前核对。

微软公开文档确认默认搜索受 SafeProcessSearchMode 与进程级
SetSearchPathMode 影响。因此不能仅查询注册表就声称覆盖进程模式，
也不能用固定目录顺序冒认原生默认搜索语义。此次只研究 API 文档，
没有导入外部实现代码：
[SearchPathW](https://learn.microsoft.com/en-us/windows/win32/api/processenv/nf-processenv-searchpathw)、
[SetSearchPathMode](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-setsearchpathmode)。

build-search-core.cmd 的 /W4 /WX 构建通过。search-core.exe 测试：
映射目录中同名 A/B 文件的首项选择和真实读回；D/C 同目录仍返回 D；
C: 相对目录；扩展名与带目录文件名；容量探询/不足/file_part；排除
目录；遮蔽已确认存在的宿主 C:/Windows/win.ini；Unicode 文件；输入
输出重叠；宿主 cwd 不变。随后临时重命名测试自有 backing 根目录，
确认原映射文件找不到且宿主隐藏文件仍找不到；恢复根后再次成功。
所有操作仅在本次新建测试目录内，恢复动作在失败清理分支也执行。
最终日志由 boundary-audit/latest-search-core.txt 指向，含身份哈希。
首次测试编译曾因 Unicode 转义写入成控制字符而失败，修正为源码的
明确 C 转义后最终构建及两轮核心测试通过。

此函数尚未通过 guest_fs/OEM 绑定调用；没有重建或发布新 worker。
runtime21 仍是先前包，不能冒认本次新源码的验证。原 SearchPath 绕过
缺口仍在产品调用链中存在。下一步须完成默认列表所有权/模式适配，
添加边界与 OEM 检查，然后接线并运行真实 PIF，而非只给显式列表加
一个宏就结束。


## 原生 SearchPath 显式列表对照与核心纠正

前节核心 PASS 仅覆盖当时断言，并非已符合全部原生搜索语义。
新增独立编写的 `test/integration/private-drives/search-native.c`，用
`build-search-native.cmd` 构建，直接观察本机 Windows API；不导入实现。
所有输入均在新建测试目录，cwd 仅更改该测试进程并在结束时恢复。
最终对照记录为 build/private-drives/boundary-audit/search-native-ee32f74623ce4a9eb885d576388f22cb，
构建与观察程序退出均为 0；观察程序只报告结果，不把行为自动判成产品通过。

实测空字符串列表、末尾空项不搜索 cwd；首项/中间空项搜索 cwd。
带相对目录的文件名仍按列表搜索，绝对路径和盘内相对路径独立解析。
SearchPathW 可以返回目录。带引号列表未命中文件，暂未建立其精确错误码契约。
此前核心把所有含分隔符文件名视为独立路径、处理末尾空项为 cwd、排除目录，
均与上述实测不符。现已在 owned guest_files 核心纠正这三处行为，增加断言。

更新后的 search-core 构建 /W4 /WX 通过，运行退出 0，保留此前映射隔离、
目录消失不回退、guest 拼写、容量、Unicode、输入输出重叠断言并增加上述用例。
具体记录由 build/private-drives/boundary-audit/latest-search-core.txt 指向，含
源码/可执行文件哈希、启动 PID/时间、日志和退出码。此后若再次运行应保留旧记录。
仍未接入 OEM SearchPathW，未构建新产品包，不能宣称 DOS/PIF 搜索缺口已修复。
默认列表及其策略归属、OEM 转换、错误码兼容和产品运行验证仍待完成。


## 默认搜索模式实测：system path 不等于环境变量 PATH

再次核对微软 SearchPathW / SetSearchPathMode 公开文档（链接见上节），
并对 src/ntvdm-exe、src/compat、src/mvdm-host 的 C/H 搜索模式设置调用做
只读搜索，未发现 SetSearchPathMode 调用。该源码搜索不是其他 DLL 绝不
改变进程模式的证明，也不能作为读取完整原生默认列表的替代。
未找到公开文档足以支持 RtlGetSearchPath/RtlReleasePath 的 ABI，未采用它们。

扩展独立编写的 search-native.c：在新建目录中分别放置同名空数据文件，
仅改变测试进程的 PATH 和 SetSearchPathMode，观察 NULL-list SearchPathW。
初次假设 safe 模式把 cwd 排到 PATH 后面，在
build/private-drives/boundary-audit/search-native-44f8623153a347a5bb42dbc78d82a150
以退出 72 失败；实际两种模式均返回 cwd 中的文件。保留失败记录，不把
微软文档中的 system path 当成环境变量 PATH。

随后增加当前目录与系统目录同名 kernel32.dll 对照。当前目录的文件只是
本测试新建的空数据哨兵，绝不加载/执行；系统文件只查找名称，不复制、不写入。
最终记录：build/private-drives/boundary-audit/search-native-0ae4815a63d94fca9bde906403d67bd0，
构建 /W4 /WX 退出 0，运行退出 0，源码/EXE 哈希与 PID/时间保留。
unsafe 模式找到测试 cwd 的 kernel32.dll；safe 模式返回
C:/WINDOWS/SYSTEM32/kernel32.dll。说明本机 x86 API 的模式确实改变 cwd 与
系统目录顺序，同时 cwd 仍在 PATH 之前。最终程序对 cwd/PATH 顺序有断言，
系统目录对照目前是记录输出的观察项，不能冒称两项均为自动断言。

所有新建文件在各次输入目录；模式与 PATH 只属观察进程，不改变宿主注册表、
系统目录、产品 worker 或既有安装。未重建产品。该结果消除了一个错误的
默认列表构造假设，但默认模式所有权/完整目录列表仍须落实，SearchPathW
产品缺口未关闭。不能以固定 safe 列表冒称原生等价，也不能用 native 查找
之后的反向映射掩盖缺口。下一步是确定可验证的默认策略来源并接通统一边界。


## 统一 SearchPathW 接线与显式 guest 默认策略

实现决策：映射 context 的 NULL-list 搜索采用固定的 guest 策略：程序目录、
guest cwd、系统目录、Windows 目录、进程 PATH。目录名由公开 Win32 API
取得，cwd 用点号交给当前 VM context 解析，每个候选都进入同一 resolver。
这些目录名不是 host-resource 例外，不允许穿透被覆盖的盘符。
这是映射环境的明确策略，不声称追踪原生进程/注册表的 safe-search 设置；
未配置映射时仍直接调用原生 SearchPathW。此兼容差异需在最终用户说明中保留。
不会调用 SetSearchPathMode 改变 worker 的宿主搜索行为。

新增 compat_fs_SearchPathW，先选择当前 context，选择失败直接失败；显式
列表进入既有核心，NULL 列表构造上述次序后进入同一核心。长度、分配与目录
获取错误均返回失败，不回退原生查找。现有 owned guest_file_bindings_w.h
新增一个宏，因此 OEM process.c 已有的公共头可同时覆盖两次容量/实际搜索。
未增加镜像源码改动，也没有改 cmdkeyb/WOW 等尚未完成所有权审核的混合入口。

search-binding-gap.c 从缺口复现转成修复回归；旧 CONFIRMED_GAP 的二进制/
日志保留。新测试 /W4 /WX 构建与运行退出 0：隐藏宿主 C:/Windows/win.ini、
找到映射唯一文件、NULL-list 命中 guest cwd、切换 guest cwd 后从映射 PATH
命中、解除绑定后原生查找恢复。测试仅改变自身进程 PATH，文件在 owned root。
记录由 build/private-drives/boundary-audit/latest-search-binding.txt 指向。
这证明公共头与 wrapper，不替代原版 OEM 编码转换/实际 guest PIF 运行。
受影响 worker 构建已启动；结果及运行包身份在后续记录，暂不宣称新包通过。


### Search 接线后的 worker 与基础 DOS 回归

受影响 worker 构建退出 0，runtime22 coherent staging 通过。原版选中
OEM process.obj 的符号由 __imp__SearchPathW@24 改为
_compat_fs_SearchPathW@24；SearchPathOem@24 保留。源码、对象和实际包
ntvdm.exe 哈希、构建/装包/符号输出由 boundary-audit/latest-search-worker.txt
指向的记录保存。未覆盖 runtime21 或共享安装。

真实 DOS 命令：run-dos.ps1 -PackageRoot build/private-drives/runtime22
-SkipBuild -FreshPackageIdentity。使用桌面能力 token 启动后台 runner。
build/private-drives/dos-8ad179f975c54951a31c14023da02766 中 observer 的
result=exited/exit=0x00000025、精确 DOS-MAP-OK 文件及目录断言共同通过，
runner/observer 退出 0。worker 退出被观察到，原始 watcher 值为 000000ff，
不将其说成 worker 退出 0。物理运行副本 O:/tmp/n7CA 在结束后确认不存在。
基础 DOS 回归不证明 PIF 默认搜索调用已经实际发生，也不覆盖 OEM DBCS、
默认同名优先级、Win95 或新增搜索代码的多 VM 生命周期。


## 实际 OEM 对象与 PIF 默认搜索运行对照

扩展既有 oem-boundary.c，仍链接 worker 实际选中的 oemuni/file.obj 和
process.obj。oem-mapped-boundary-fixture.exe 构建/运行退出 0，输出
SEARCH_PASS OEMCP=437。新增断言为 SearchPathOem 容量探询、少一字节缓冲区
不写入、NULL-list 的当前 guest 目录、返回 file_part、非 ASCII OEM 文件名、
隐藏宿主文件，以及 selector 注入 ERROR_INVALID_STATE 时不得转原生查找。
同时保留原文件身份/读回/枚举/目录/临时文件断言。证据由
boundary-audit/latest-search-oem.txt 指向，含对象与 EXE 哈希。
本轮最初把测试段误插入文件初始化前；只编译、未运行，审读后移到真实映射
文件创建之后重新构建再运行。没有将该未运行版本当作验证。
该实测为本机 CP437；CP932/DBCS 尚不能据此声称通过。

新增 run-dos.ps1 -PifSearchCheck 和 prepare-search-pif.cmd，沿用独立物理包、
原版 guest 字节与原有私有桌面观察。PIF 来自已有测试模板，经既有 PIF.EXE
更新为 PROGRAM=DRVTEST.COM、DIRECTORY=C:/EMPTY，进程 PATH 包含 C:/BIN。
测试程序复制到映射 backing/BIN，工作目录为空；保持既有 DOS-MAP-OK 与
退出 37 的联合断言。PIF 文件及工具/脚本/载荷身份保留，既有安装不变。

初轮 runtime22 在 dos-4f663c0ca0ba446b9794515de467e2e7 通过，runtime21 在
 dos-52f88ec6b9614617badb04a6eaad9cb4 超时且没有 guest 结果。审读发现初轮
仍保留 stage/tests/DRVTEST.COM，虽旧包已失败，仍收紧为复制后删除这一份
测试自身生成的副本，只保留映射 BIN 中的程序，再做完全相同输入的成对对照：

| 包 | build/private-drives 下的记录 | 结果 |
| --- | --- | --- |
| runtime22 | dos-8a845600b83b47ca82a509f962807b52 | PIF 启动，DOS-MAP-OK，observer result=exited、exit=0x25，runner 0 |
| runtime21 | dos-cecbac85cfa640788c74b80865b8a9b5 | observer result=timeout、exit=0x53504354，无结果文件，runner 1 |

两次结束后均确认物理 stage 不存在。旧包的失败是本用例灵敏度证据，不冒称
已通过诊断确认某一条内部调用的执行位置。当前新包证明真实 PIF 可以从映射
PATH 找到并执行 DOS 载荷，载荷读写/枚举映射文件并正确回报预期 guest 退出码。
不把 observer 自身退出 0 当成旧包通过。该对照不覆盖 Win95、DBCS、所有
默认顺序冲突或多 VM 的新搜索行为。新的测试没有修改产品源码，runtime22
身份保持上一轮构建；没有发布、提交或声明完整映射目标完成。


## runtime22 无映射回归与真实映射核心的 CP932 输出边界

runtime22 的 run-dos.ps1 -NoMapping -SkipBuild -FreshPackageIdentity 对照在
build/private-drives/dos-627ff880c53c4ccfb432c47be64df04f 通过：observer
result=exited、guest exit=0x0a、没有映射结果文件、worker 退出已观察，runner 0。
这是预期的无映射负结果，不把 guest 10 说成成功文件操作。stage 事后不存在。

既有 oemuni_dbcs_fixture.c 以前的 SearchPathW 替身固定返回路径，不能证明
实际映射核心。现增加 mapped_search_case：测试进程临时创建 backing/配置，
通过显式 context 在 C:/表 下创建 x.txt，切换 guest cwd；原版 process.c
的 SearchPathOem 经已有测试替身转发 compat_fs_SearchPathW，从真实映射文件
查找结果。仅输出 RtlUnicodeStringToOemString/Size 使用既有 CP932 测试转换器；
输入 x.txt 是 ASCII，宿主代码页没有改变。包含表字的 CP932 路径具有 0x5c
尾字节，检查输出长度 11、容量需求 12、file_part 为 output+6，不能按字节
误把它当分隔符。容量 0 至 13、边界 canary、计数分配释放及隐藏宿主 C:/Windows
文件断言通过。上下文始终解除绑定并释放，输出目录为新建 owned fixture 目录。

目标 oemuni-dbcs-fixture.exe 构建/运行退出 0，原先所有容量/故障用例继续通过，
新标记 MAPPED_SEARCH_CP932_OUTPUT_REAL_CORE_CAPACITY_FILEPART_HOST_MASK_PASS。
构建仍有原包装/测试展开的历史编译警告，未声称 /WX 无警告。证据、启动 PID、
时间及源码/EXE 哈希由 boundary-audit/latest-search-dbcs.txt 指向。
此结果为原版包装算法 + 测试输出编码器 + 实际映射核心的组合测试，不能外推
为实际 CP932 系统、双字节输入转换、日文 guest 或全部 DBCS 兼容性通过。
本轮未改产品源文件/运行包，runtime22 身份未变。


## Win95 实际安装副本的映射/无映射运行

新增 test/integration/private-drives/run-win95.ps1，复用
New-Win95ProbeCopy.ps1 的源哈希、等长 hive 路径迁移、owned 安装目录标识，
以及现有 win31_runtime_matrix_test.ps1 的 Windows95/Win95ExitBoundary 分支。
先检查私有桌面能力，再复制 O:/WINDOWS 到独立 O:/tmp 三字符目录，选择
DOSONLY=0、multitask payload=0 的增强模式 profile（INSIGNIA 实例驱动保留）。
矩阵自行生成唯一物理运行包，记录组件 UUID/哈希。原安装只读；最终再次核对
每个原文件哈希，退出现有进程作用域后回收安装及运行副本。

使用同一 runtime22 依次运行：

| 命令参数（run-win95.ps1） | build/private-drives 下证据 | 结果 |
| --- | --- | --- |
| -PackageRoot build/private-drives/runtime22 -NoMapping | win95-11352918bdc84b239239428f6b630af9 | 启动/桌面/模式探针通过，无映射结果文件 |
| -PackageRoot build/private-drives/runtime22 | win95-877ed5836c2140858553598d417d3348 | 同上，并取得映射文件探针精确结果 |

映射用例复用独立编写的 W31MAP.EXE（名称/输出沿用 Win31，不意味着此次运行
是 Win31）：真实 Win16 task 用 _lopen/_lread 读 C:/MARKER.TXT 的 MAPPED，
宿主已确认存在的 C:/Windows/win.ini 必须打不开，再在映射目录写
WIN31-MAP-OK CRLF，最后调用 ExitWindows。此次 guest 是真实复制的 Win95。
输出与矩阵的 probeStarted/progmanAndMode 一起核验，不凭截图或进程存在判定。

两次 runner/matrix 退出 0，矩阵均为 exitAccepted=true、knownExitOne=true、
normalExit=false。也就是说使用既有 Win95 退出码 1 的明确边界，不冒称退出码
0 或完整正常退休通过。无映射包的 ntvdm64.ini 确认不存在；映射包记录其精确
内容。每次 fixture-identities.json、components.json 和 matrix inputs 保留
探针/脚本/实际运行身份；source-unchanged.txt 确认源哈希未变。
cleanup-observation.json 确认两个安装副本与运行副本已不存在。

此证据覆盖 Win95 下这一 Win16 文件读写及宿主同盘遮蔽场景；不证明所有
Win95 DOS VM、取消/销毁、raw-volume、WOW host launch 或运行包所在盘映射。
本轮未修改产品源码，runtime22 身份未变，未发布到共享安装。


## 非法搜索列表项阻断后续有效项：已复现并修正核心

新增原生 SearchPathW 对照：列表中带引号的无效目录后接有效 one，原生 API
命中 one/tool.exe。相同结构的映射列表在未修复核心上退出 1，line=63、
ERROR_INVALID_NAME=123，未搜索后续 C:/one。证据为
build/private-drives/boundary-audit/search-invalid-006be74bb8824ec2b7e25b628090f32f，
保留原生结果、修复前核心结果、源码/二进制哈希与启动记录。

guest_files.c 的搜索循环现将候选解析/属性查询的 INVALID_NAME 与既有的
FILE_NOT_FOUND/PATH_NOT_FOUND 一起视为未命中，并继续下一个显式列表项。
独立限定路径的解析错误仍直接返回；OOM、访问拒绝、上下文/映射故障等并未
加入忽略列表，也没有调用原生 SearchPath 或尝试宿主同名盘。新核心 /W4 /WX
构建与扩展回归退出 0，包含此前目标消失不回退等用例，证据位于同记录 fixed/。
本次只完成核心修复与测试；尚未重建 worker/运行包，runtime22 不覆盖这一修改。


## 无效 PATH 项修复的实际 PIF 对照

上述 INVALID_NAME 跳过修复已完成受影响 worker 构建和 runtime23 coherent
staging，均退出 0；源码与 ntvdm.exe 身份由
boundary-audit/latest-search-invalid-worker.txt 指向。runtime22 原包保留。
新增 -InvalidSearchItem（必须同时 -PifSearchCheck），实际进程 PATH 以带
引号的无效 C:/BIN 项开始，再接有效 C:/BIN，保存 search-path.txt。载荷仍
只存在于映射 BIN，PIF 启动目录为空。未修改其他测试模式。

串行运行 run-dos.ps1 -SkipBuild -FreshPackageIdentity -PifSearchCheck
-InvalidSearchItem，分别指定 runtime23、runtime22：

| 包 | build/private-drives 下记录 | 结果 |
| --- | --- | --- |
| runtime23 | dos-902f584b16e34d438c5c19a8e46d0750 | DOS-MAP-OK，guest exit=0x25，runner 0 |
| runtime22 | dos-859aebd8470446bd8f6c91b8ee9e2114 | timeout/0x53504354，没有 guest 结果，runner 1 |

两次均记录实际有效 PATH、组件 UUID/哈希、独立物理 stage 与脚本/载荷身份。
结束后两个 stage 均不存在。此结果与修复前后核心对照共同证明本错误可导致
实际 PIF 启动失败，修复后启动及载荷中的映射文件操作通过；不把旧包 observer
进程自身退出 0 当成通过。runtime23 未运行 Win95；runtime22 的 Win95 结果
仍仅归属原包，不冒认新包的广泛回归或完整任务验收。


## 运行包所在盘映射：重测旧限制并定位 guest COMMAND 依赖

当前初始化实际执行 compat_product_path_w -> drives_open -> guest bind ->
NIDDB begin，未找到早期“运行包所在盘一律拒绝”的分支。因此撤销沿用该旧结论
作为当前源码事实的做法；任意盘映射仍未验收，但原因需要以当前包重测。

runtime23、run-dos.ps1 -SkipBuild -FreshPackageIdentity -MapRuntimeDrive，
各自新建物理包并额外映射包所在的 O: 到 owned driveroot，测试 COM 放在该
映射目录对应的 guest tests 路径。三种输入的结果如下（C: 映射仍保留）：

| 额外输入 | build/private-drives 下证据 | 结果 |
| --- | --- | --- |
| -MirrorRuntimeFiles | dos-167b5a2152d64630a92e835bea6f7620 | DOS-MAP-OK、guest exit 37、runner 0 |
| 无运行文件副本，仅测试 COM | dos-c63b67dbee9f43bb9fa96fdad5c05887 | timeout/0x53504354、无结果，runner 1 |
| 新增 -RuntimeCommandOnly | dos-6ee41fa73d64490d9cdc516e2dbe9892 | DOS-MAP-OK、guest exit 37、runner 0 |

COMMAND-only 只补入对应 guest system32/COMMAND.COM，未复制其余运行文件。
源/副本 SHA256 同为 1A06FD74CEAD8820DA111C42312A517AA239931F6BDC8C5FE8F586BC7E1A4ACE，
记录在 runtime-command-copy.json；不修改原版字节。三个 stage 均已确认不存在。
这些是测试输入条件，不是产品自动复制功能，也不能声称空映射目录已可启动。

源码边界相符：demmisc.c 的 ntdos.sys 打开已明确走 compat_host_file_create_oem，
输入为宿主构造的 package 路径；cmdconf.c 的 ExpandConfigFiles 则生成
shell=<achSysRoot>\System32\command.com /p <achSysRoot>\system32，
这是给 DOS 的 guest 文件名。cmdmisc.c 的 cmdComSpec 在 COMMAND 已经运行后
接收 guest 给出的路径，不能靠修改它解决第一次加载。

目前结论仅为本 DOS 用例中 COMMAND 的 guest 可见性足以解释启动差异，并非
全部配置/驱动/Windows 启动文件清单。后续需要为 host-produced/guest-consumed
启动媒体建立有归属、唯一命名、失败清理和退出回收的提供方式，并核对 SHELL
及 /p/COMSPEC 的原有语义。不得加按文件名豁免映射的读取，不覆盖用户现存文件，
也不能把测试复制整包包装成已完成的产品方案。本轮没有产品源码变化。

## 启动介质接入及第一轮真实退出反例

新增 owned guest_boot_media 模块：从调用者打开的原版 package handle 复制字节，
在已有 guest 临时目录创建唯一子目录/COMMAND.COM；路径仍经过同一 resolver。
context clone 固定其目录/alias 快照，清理按卷号和 file index 核验并使用 handle
删除，不覆盖现存对象，不递归删除替换文件。prepare 失败仍可返回待清理 owner。
原版 guest 文件不修改、不重建。guest_boot_shell 在生成 SHELL 时同时替换程序名
和 /p 目录，保留完整 COMMAND.COM 文件名，列表由 worker 持有。

build/private-drives/boot-media-db053f76b0ee41c7998cedd97ff38918：
build-boot-media.cmd /W4 /WX 构建退出 0，boot-media.exe 测试退出 0。
8193 字节跨块复制、唯一目录、占用后重试、替换文件保留、缺失父目录失败、
源 context 关闭后回收均通过。这些不是强制杀进程或原版 DOS 生命周期证据。

runtime24 构建和 coherent staging 通过。run-dos.ps1 -SkipBuild
-FreshPackageIdentity -MapRuntimeDrive（无 RuntimeCommandOnly/MirrorRuntimeFiles）
的 dos-044e5e01553c4279867916471c119d30 得到 DOS-MAP-OK、guest exit 37，
worker 退出已观察；但 mapped-tree.json 明确保留 temp/N86B4381/COMMAND.COM。
worker exit ff 与旧 runtime23 的 COMMAND-only 控制一致，不能把 ff 自行解释为
新错误，也不能把 runner PASS 解释为启动介质清理 PASS。
普通映射 dos-82d2e63113734083b1a2d90801fd8e8d 和无配置
 dos-0b0b087740f342e384c23e17f84dbc2b 也通过原有 DOS 断言。
首次将 PackageRoot 错传 SYSTEM32 的 dos-a81d944fd64f4fc3a85f95f7662fe94a
在 staging/identity refresh 失败，未运行 guest，日志保留。

源码确认 host_terminate 直接 ExitProcess，正常路径不会返回 worker main cleanup。
因此在 host_applClose 的 DeleteConfigFiles 后增加同一 owner 的 shutdown；失败
令 VdmExitCode 为 ERROR_PROCESS_ABORTED，保留原有无失败退出码。main cleanup
仍覆盖返回/初始化失败路径。run-dos 新增 RequireBootCleanup：只允许有效映射及
默认 temp，要求已观察 worker 退出、temp 存在且为空。新退出钩子的运行时验证待续。
后续 runtime25 已通过新增退出钩子验证：dos-56efab05cb1a40f291fe508107e4913e
（MapRuntimeDrive/RequireBootCleanup，无人工 COMMAND 副本）同时满足结果文本、
guest exit 37、worker 退出及 temp 空目录。worker exit 仍 ff，保留原语义。
该次 boot-cleanup.json 的空数组成员表达成 [null]，mapped-tree.json 明确无残留；
随后修正记录表达式，不改变测试条件。普通映射加 RequireBootCleanup 的
 dos-08ad7efa84984d9e9a1c2af16f13020b 通过，residual=[]；无配置
 dos-116cfdf939d64b1d92602837633ebd31 通过原有 guest exit 10 对照。
旧 runtime24 同样运行 MapRuntimeDrive/RequireBootCleanup 的
 dos-b625171a1a2843558a095588d2b217d6 在启动成功后因残留而 runner 1，负对照有效。
新包构建/staging 及各背景 PID、开始时间、stdout/stderr/exit 保存在
boundary-audit/latest-boot-worker.txt 指向的目录。runtime24/25 均保留不覆盖。

本轮结论是实际 DOS 启动和受控原有退出回收通过，不含强杀、取消、源文件读取
中断、目录被外部改名、guest Win31/95、多 VM transient reload 等扩大场景。
新模块没有改变 shared resolver 的路径映射，也没有按 COMMAND 文件名绕过 guest
映射；宿主读取只针对自己构造的 package 输入。全部工作仍为 T486 S1 未交付状态。
## runtime25 Windows guest 启动路径回归

使用 run-win31.ps1 -PackageRoot build/private-drives/runtime25 -InstanceDriver，
背景入口/开始时间/PID/退出码在 boundary-audit/latest-boot-windows.txt 指向的目录。
win31-cebd4f01b9464ea99a2bc33449f40b93：环境检查及复制原版非配置文件哈希通过，
INSIGNIA.386 明确启用并核验。Win16 探针读 mapped marker、拒绝宿主 C 文件、
写出 WIN31-MAP-OK；matrix 的 probeStarted、progmanAndMode、normalExit 均 true，
runner 0。cleanup-observation.json 确认物理包和安装副本不存在。
此用例没有独立记录启动媒体残留，不能用测试目录删除代替正常回收证据；
回收结论仍限于上一节 DOS RequireBootCleanup。也不代表 Win31 多 VM/取消通过。

旧 proposal 的“selected mechanism”仍把已放弃的 process device map 写为现行方案，
现已明确改为 shared resolver，保留旧实验索引和未验收边界。未改产品源码。
同包 run-win95.ps1 -PackageRoot build/private-drives/runtime25：
win95-f0127c6391d84744aab0d96020ba96ca 通过 mapped marker、host C mask、
WIN31-MAP-OK 文件结果（沿用 Win16 探针名字），runner/matrix exit 0。
probeStarted/progmanAndMode/exitAccepted 为 true，normalExit=false、
knownExitOne=true；保持既有 Win95 exit-1 边界，不认作正常 Windows 退出。
source-unchanged.txt 确认原安装全部登记文件哈希未变；cleanup-observation.json
确认 physical stage 与 O:/tmp/f01 安装副本不存在。输入 package manifest/复制
身份、matrix inputs 及 observer 均保存。observer 的 image-identity=unavailable
不能当运行映像身份成功证据，包校验依据 components.json 和 matrix inputs。
未记录 Windows 运行中的启动副本独立回收状态，也未执行此包双 VM/取消场景。
## runtime25 等待中管理取消与回收

run-dos.ps1 新增 CancelOnReady，要求 SubstCheck 和 RequireBootCleanup。
DRVSUB.COM 已读出 mapped marker、拒绝 host C Windows、创建 C:/DPROBE，
71AA 创建并查询私有 Z 后写 SUBST.ON，等待 SUBST.ACK。取消测试不写 ACK，
通过 exact-stage 路径确认唯一 worker、持有其进程 handle，再请求管理关闭。
这是就绪但未正常完成的 DOS 任务，不冒认后续 Z 文件读写已经执行。

工具纠正记录：dos-0dfef504a03f4d3da8e43c4e4737ff8e 错用产品 ntmon.exe
--terminate，18 秒未返回；其 wmain(void) 是交互监视器，不支持该 CLI。
该轮随后执行测试清场，不算产品取消证据。改用现有 monitor_rpc_test.c 的
monitor-rpc-test.exe，build-management.cmd 构建 x64 目标通过，作为 BindTestIdentity
输入绑定到隔离包后调用。dos-76468602695048b9b1c0c1e8ed566121 因 CMD 接收到
斜线混用的 COM 源路径而准备失败、未启动 guest；Resolve-Path 后重试。
这些失败均保留；没有以 timeout 为由重发同一个尚在执行的请求。

runtime25 的 dos-9742cb66ff514373a6a702e7d3374e19：管理客户端 0，
明确记录 authenticated RPC accepted selected live node close；目标 worker 255，
launcher observer result=exited / exit=0x42b（进程中止），无 RESULT.TXT、无 ACK，
SUBST.ON 保留，worker 已退出，host Z 不存在。boot-cleanup.json 的 residual=[]。
cancel-result.json 的 beforeScopeCleanup=true 表明这些断言先于测试清场。

同样参数在 runtime24 的 dos-0e8f77fe00134f85bb3fb7a30db61187：管理请求成功、
worker 255、launcher 0x42b，但 temp/N87AA19A 残留，回收断言失败，runner 1。
此负对照表明同样的进程退出不能代替资源回收证据。所有背景运行 PID/时间/日志/
退出码由 boundary-audit/latest-boot-cancel.txt 定位。包和原 guest 均未改变。

已证实范围：单 DOS worker 在上述等待点经管理 RPC 取消后启动媒体回收。
未经授权协议直接强杀进程、并发配置生成时取消、Windows 多 VM 取消、嵌套 worker
仍未验证。此次只是测试接入及证据，不宣称取消场景全部完成。
## runtime25 双 VM 回归与空映射启动边界修正

run-win31.ps1 -PackageRoot build/private-drives/runtime25 -InstanceDriver
-VmPair -ExecParent -FirstVm A/B 串行各自运行独立安装副本。
A-first：win31-b6fafecb8a764e19849626cb4e996019；
B-first：win31-bae675c7263f45fbb0d9ea976191943f。
两者 A/B.RUN 的 VM handle 分别为 2、3；both-vm-workers.json 记录唯一 worker。
每个 VM 建立 Z 指向不同 C 子目录，写自己的字节，交错等待后读回自身字节；
独立 INT21 EXEC 父程序取得返回类型/码零才写 RET=OK。两次 A/B.RET 均 OK，
pairDone/normalExit 为 true，runner 0。cleanup-identities.json 确认副本已删除。
背景 PID/命令/退出码见 boundary-audit/latest-boot-vmpair.txt。
这不修复历史 BAT/COMMAND 返回异常，不覆盖 VM 销毁复用、取消或窗口焦点输入。

同时源码检查发现 guest_boot_shell 仅按 context 指针判断是否需要临时启动媒体，
而无配置时仍可存在 mask=0 的默认 context。其他共享文件接口按 mask 选择 native
行为，因此该启动边界应同样处理。新增 boot-shell-no-map.c 链接实际 formatter、
context 与媒体模块，仅 package-path 提供者替换为计数/拒绝输入：空映射下不得
调用它，不得改传入原 SHELL 行。修复前 format=0/package_calls=1、fixture exit1；
修复后用 !compat_guest_drives_mask(context) 直接保留原行，缺失 INI 和空 [Drives]
两例均 format=1/package_calls=0/unchanged=1、exit0。/W4 /WX 构建通过。
计数提供者测试仅证明无映射分支，不替代真实 DOS 启动测试。
证据由 boundary-audit/latest-boot-nomap.txt 定位，修复前二进制保留为 before.exe。
runtime25 双 VM 证据对应此前固定包，不冒认上述新源码已经运行时验证。

后续 runtime26 affected worker build 和 coherent staging 通过。run-dos.ps1
-SkipBuild -FreshPackageIdentity -NoMapping：dos-048dbc1a19774349b473a5934656f63d
符合无映射 guest exit 10、无结果文件对照。-MapRuntimeDrive -RequireBootCleanup：
dos-e190ddcfac22464eba44dc06c565d5ce 符合 DOS-MAP-OK、guest exit 37、worker 退出及
临时目录为空。两者 runner 0，cleanup-observation.json 确认 stage 删除。
runtime25 的 Windows/取消证据仍按原包归属，runtime26 本轮未重跑这些场景。

## 用户指令：撤销所有启动补偿与同类绕过

用户明确要求运行盘被遮住后仍按原逻辑执行：映射目标缺文件可自然失败，不能
为了启动成功复制文件或绕过映射。这覆盖此前自行引入的自动启动介质设计。

已撤销：guest_boot_media/shell 四个产品文件、构建单元、cmdconf SHELL 改写、
worker/main 和 host_applClose 的媒体清理钩子及该模块专用测试。NTDOS.SYS 的
compat_host_file_create_oem 特例也撤销，恢复原 CreateFileOem。demmisc.c 和
nt_reset.c 相对独立工作树基线无 diff。OEM 专用 host-open 导出删除；共享 W 层
native open 改成文件私有 resolved_file_open，只接收已解析路径。原版 OEM
FILE_WRITE_ATTRIBUTES 权限重试保留，重试同一路径，不是宿主路径回退。

早期未接入产品的 process-device-map、host resource 预热、cwd rebind 原型源码
和其已失效测试入口也删除。保留原始实验日志；撤销不改写旧结果。刚测得的
runtime26 强杀残留（dos-3908b2510a804ad9a7f313856625b529）及 delete-on-close
顺序实验属于被撤回方案，不再据此开发新服务或回收协议。

保留的是统一 resolver、guest 文件 API 绑定、VM context 和原有临时配置文件
操作。配置生成逻辑仍由原代码决定，文件名返回/删除统一经过映射。没有新增
文件名白名单、自动准备 guest 运行目录或配置失败回退。测试中的显式复制原版
运行文件只代表用户提供目录内容，不是产品能力。

更新后的 guest-paths 原生测试退出 0：package-named-file-uses-the-same-guest-map
和 selector 错误不调用 native provider 均通过。affected worker build 和 coherent
runtime27 staging 通过。背景 PID/时间/日志/退出码由
boundary-audit/latest-no-compensation.txt 定位。实际 DOS 对照：

| 输入 | build/private-drives 证据 | 观察 |
| --- | --- | --- |
| 仅 C 映射 | dos-f70c27f718384d6f91f7e0fc5b78d347 | DOS-MAP-OK、guest exit37、runner0 |
| 另映射运行盘，仅提供测试 COM | dos-0dcd659588c44191a914ca4575d05753 | 无 guest 结果、无补偿副本；launcher exit0、worker ff，成功断言失败/runner1 |
| 另映射运行盘，测试显式 MirrorRuntimeFiles | dos-5a6f9ace61fd4f13897dfde1080c4442 | DOS-MAP-OK、guest exit37、runner0 |
| 无映射 | dos-8198ddc052cb4e339e129c755e7cee22 | 原无映射对照 guest exit10、无结果、runner0 |

缺文件对照不是“退出码已正确报错”的证明；事实是 guest 未执行完成且没有补偿。
按用户指令保留原链路结果，不额外修正返回码来凑测试通过。所有隔离 stage 均已
核验删除。runtime27 的 Windows、多 VM 与交付门禁仍未完成，不把旧包结果改名。
## 撤销补偿后的实例复测与盘符查询缺口

runtime27：run-win31.ps1 -InstanceDriver -VmPair -ExecParent -FirstVm B，
win31-5c54a23f281a4f2189037887e0b949ed，runner0。A/B.RUN 记录 VM 2/3，
both-vm-workers.json 记录唯一 worker；B 先释放并取得正常 EXEC 返回，A 后释放，
两份 RET=OK。每个 VM 的 Z:/OWN.TXT 读回本角色字节，matrix.normalExit=true。
cleanup-identities.json 确认物理包和安装副本均已删除。执行记录由
boundary-audit/latest-no-compensation-windows.txt 定位。此证据不修复原 BAT 返回
异常，不覆盖嵌套 worker 或 VM 销毁/复用；未新增产品补偿。

当前源覆盖审计发现仍存在有效调用链缺口：demgset.c 的 demGetDrives 在启动时
直接 NtQueryInformationProcess(NtCurrentProcess(),ProcessDeviceMap,...)，
依据 Query.DriveType 填 PhysicalDriveTypes/nDrives。当前该文件没有 guest 查询
绑定；compat_fs_GetLogicalDrives 的存在不能覆盖此原始 NT 查询。
demdasd.c 的另一处 GetLogicalDrives 在 NEC_98 分支，不能凭搜索命中认作当前
构建调用。现有添加 Z 盘文件测试只能证明可访问，不能证明初始盘符类型表正确。
下一步应让这一实际 guest 查询使用同一个 context/map 的派生视图，保留无映射
native 行为和查询失败语义，不改变宿主 ProcessDeviceMap，不复制运行文件。
这是源码证实的覆盖缺口，尚未有真实 DOS 类型查询负对照或修复结果。
## 盘符类型查询层：原生正负对照

2026-12-02：新增共享 guest_device_map 查询适配器，读取同一个选中 context，
对原 ProcessDeviceMap Query 的 36 字节表仅覆盖配置盘与私有 SUBST 盘。
不改变宿主设备表，不加入文件供应或宿主路径回退。当前进程以外、其他查询类及
无映射情形保留 native 查询；此适配器只承诺原 Query ABI，不承诺后来的 EX。

证据 build/private-drives/query-map-8148111e9ec94deaa3cbb116afa60e8a：
build2.exit=0（/W4 /WX）；mapped2/test.exit=0，mapped-Z=3/native-Z=0，
配置 C 覆盖、空闲盘符 SUBST、目录消失后类型归零、容量错误、选择失败不改输出、
解绑后 native 表不变均通过。negative2 使用原生查询代替适配器，预期在第26行
“必须包含配置 Z”断言失败，exit1。最初 mapped/test 的 Y 已存在失败保留；
修正测试为查询空闲别名，未改产品来迁就测试。

已在 demgset.c 增加单行绑定并注册 worker/fixture 库，原函数和诊断行号不变。
这是已授权的个位数镜像修改；实际 worker 构建记录在同目录 worker.*。
原生测试不等于原 demGetDrives 调用或 DOS 类型查询已通过；仍需检查实际对象引用、
新固定包及真实 guest 对照，不能用旧 runtime27 文件访问证据替代。
## runtime28：实际 DOS 初始化盘表的敏感对照

worker 构建退出0，独立 coherent staging 退出0。新固定包 runtime28 保留；
原 runtime27 不覆盖。包组件身份由各次 components.json 记录，staging 后的身份
绑定使 worker 文件不要求与缓存二进制逐字节相同，两者哈希另存 worker-stage-hashes.json。

加强现有 AddedDriveCheck：INT21/52 取得 SYSI_DPB，按原 DPB_NEXT_DPB（偏移25）
遍历最多26项，要求含 Z（DriveNum25）。本地原 msinit.asm 调用 demGetDPBList，
后者只按 PhysicalDriveTypes 把本地固定/可移动盘加入链表；这能检验初始化查询。
结构来源是现有原 sysvar.inc/dpb.inc，与 demdasd.h 相符；未改 guest 原文件。
找不到时 guest exit33，不生成成功文件；找到后继续原 Z 选择/读/全路径/空间查询、
文件操作，最后写 DOS-MAP-OK 并 guest exit37。

相同新探针对照（执行详情仍在上述 query-map 目录）：
- runtime27：dos-d47f7ff0943b475fae7b142bcbe78bf9，guest exit0x21，无结果，runner1。
  这是预期负对照，旧包只能通过之前不查 DPB 的文件测试。
- runtime28：dos-4348fcf2dc5c4ad6a0c41dbb7b22242e，guest exit0x25，准确成功文件，runner0。
- runtime28 无配置：dos-8529b6b5582742dd90bb88159ba6c9d2，原无映射断言通过，runner0。
三次均检查隔离 stage 已删除，cleanup-observation.json 留证。DPB 两例 worker-exit
均为原 worker ff；不把它混同 guest INT21 返回码，guest 状态来自 observer.txt。
宿主 Z 始终不存在。此结果证明实际 guest 的启动盘链表已包含新增映射盘，
不证明完整 DPB 几何信息、动态盘变更、Windows 或嵌套 worker 场景已经完成。
## runtime28 Win31 双 VM 未通过；runtime27 同场景对照通过

run-win31.ps1 -InstanceDriver -VmPair -ExecParent -FirstVm A。
首轮 win31-5349b8fa97534b97846f62f1244342b7 使用 powershell.exe，在 guest 启动前
因 Get-FileHash 不可用退出，保留为测试宿主失败。随后明确使用 pwsh 重跑：
win31-a6d61f86dc104dcfa6a2d068679bda8c，preflight ready，但 runtime28 观察超时，
progmanAndMode=false、normalExit=false、pairDone=false、runner1。有 worker，
未得到双 VM 完成证据。不得计为 Windows 通过，也不得把原生/DOS 成功外推。

随后同一 pwsh、同场景使用固定 runtime27：
win31-7fa1d26d1baa4bdd8fb80c9f6bf6b8cf，pairDone=true、A.RET/B.RET=OK、
normalExit=true、runner0。两次 stage 与安装副本均不存在，cleanup-identities.json
记录。和之前 runtime27 成功记录比较，组件 InputSha256 仅 ntvdm.exe 改变，
guest-copy-identities 没有差异。以上支持调查新 worker 的回归嫌疑，尚不足以证明
具体根因或排除时序影响。下一步读取新包 CPU/实例状态，检查新增 query 与 guest
启动/实例边界；暂不扩大 Win95 测试。没有加入任何启动补偿。
背景执行记录在同 query-map 目录 w31-28*、w31-control27*，失败均保留。
runtime28 第二次同场景诊断：win31-81a757c393764865846c8f1fb8f1cd63，增加
-SnapshotMap（对应缓存链接 map 保存为 query-map/runtime28.map），仍 observer timeout、
progmanAndMode=false、pairDone=false、runner1。只读 snapshot exit0，三个非原子样本
均为 protected/paged guest IP8028D9E3、DX2FB、IF0，指令为 IN AL,DX，现场在串口
初始化附近。COM1/COM2/COM4 提示均记录 serial-ignore=True；该早期采样不能证明
整个超时期间持续卡在同一指令。尝试追加采样时已核验进程不存在，未继续读取或
重启测试。隔离包与安装副本已清理。固定 runtime28 连续两次失败、runtime27 对照
成功，保留回归嫌疑；尚未确定查询语义、实例时机或二进制布局是否为原因。
下一步以 runtime28 无映射启动和实际 PhysicalDriveTypes/nDrives 对照定位。
未改产品实现，也未重新加入启动补偿；Win95 尚未运行此包。
## runtime28 分解对照：基础 Win31 映射通过，双 VM 仍待定位

未改 runtime28 产品；所有运行用 pwsh、InstanceDriver：
- NoMapping StartupOnly：win31-e79fc022de43452faa85bd4dbc07fc79，progmanAndMode、
  normalExit、passed 均 true，runner0。
- 映射 StartupOnly：win31-a67f615123054172938a14ea379b941d，正常启动/退出、runner0。
- 映射单 Win16 文件探针：win31-a269a67d90df490fb21d9699c663f573，准确 WIN31-MAP-OK，
  normalExit=true、runner0，包含映射读写与宿主文件隐藏断言。
三次物理包与安装副本均已清理，cleanup-identities.json 留证。

只读 ccpu_worker_snapshot 增加可选 PhysicalDriveTypes[26] 和 WORD nDrives 读取，
独立 build-snapshot.cmd /W4 /WX 构建通过，不改产品或 guest 状态。有映射启动现场
记录 count5，C/D/E/G/O/X/Y 为3、I为5、其余为0；之后 Windows 正常退出。
早期串口 IN 指令现场也出现在这一成功运行，因此不能据该样本认定串口死锁。
无映射运行补采样时 worker 已结束，未采得盘表，不将缺少样本说成通过。

这些对照否定“一般 Win31 启动或基本映射必然失败”的概括，但不消除 runtime28
两次双 VM 超时及 runtime27 同场景通过的差异。下一步聚焦双 VM controller/实例
创建阶段，采集串口提示处理之后的状态，而不是据早期快照修改盘表逻辑。
执行记录仍由 query-map 目录 w31-nomap28、w31-mapped-start28、w31-file28 定位。
## runtime28 双 VM 阶段定位与同包成功

重新核对两次失败目录：都有 PAIR7/8/9.STP，没有 A.PAR。这证明 controller 已运行，
A 窗口已找到且测试已发送 A.COM；不是 Windows/controller 从未启动。原 matrix 的
progmanAndMode=false 是未取得最终标记，不能倒推其完全未运行。

测试脚本新增可选 -SnapshotAfterPairInput，必须搭配 VmPair/SnapshotMap；只在
PAIR9.STP 存在后采样，避免原先启动早期串口状态。产品 runtime28 没有变化。
win31-f0cc1587ab7847afbf559358e1a4897d：A-first/ExecParent 全链通过，runner0；
A.RUN=41-02-00、B.RUN=42-03-00，唯一 worker36244，A.RET/B.RET=OK，pairDone=true，
normalExit=true。隔离安装及物理包已删除。每 VM 私有 Z 写入/读回由原探针断言。
晚阶段采样盘表 count5/C3，与成功纯启动样本相同；三个非原子样本位于 VMM 区，
不能用其静止 IP 推断卡死，因为之后完整测试通过。背景记录 w31-input28.*。

同包新增成功证据不抹去两次失败，也不构成修复声明。目前只能排除“此包必然无法
完成双 VM”，输入准备/调度时序仍是待验证方向。应保留窗口找到、发键完成、DOS
程序入口三种不同事实，避免把发送输入当成程序开始。下一轮关注该边界及其他
既定验收场景；不得增加产品文件供应、宿主回退或 guest 修改来凑通过。
## runtime28 Win95 文件映射及后续跨进程边界

run-win95.ps1 -PackageRoot build/private-drives/runtime28，
win95-42f06736171241bcb768c4d35993a6d6：准确 WIN31-MAP-OK，guestFile=true、runner0。
normalExit=false、knownExitOne=true，仍使用原有 Win95 exit-one 接受边界，不宣称
正常 Windows 退出。source-unchanged.txt 确认原安装清单哈希未变；物理包和等长
安装副本 O:/tmp/42f 均已清理，cleanup-identities.json 记录。组件身份与输入在该
目录；背景 PID/命令/状态见 query-map/w95-28.*。此证据不是 Win95 DOS 多 VM 通过。

源码继续沿实际启动绑定核查（不是仅搜索原 CreateProcess）：
cmdexec.c -> command_process_binding -> compat/command_process.c ->
ntvdm-exe/win32/command_process_compat.c -> run16。多 VM 路径从
mvdm_vm_capture.c 的 AH47 guest 目录字符串进入 mvdm_command_capture_create；
mvdm_command_launch.c 只做 OEM/ANSI 转换，mvdm_command_launch_request.c 复制绝对
目录和命令，最终 ntvdm_command_launch_start 把 request.directory 交给宿主创建。
这些文件未见 guest_fs 解析调用。已确认的风险是 guest C:/目录仍按同名宿主目录
提交到新进程；命令服务及宿主 COMSPEC 有原始分类，不能盲目替换整个命令文本。
后续先用捕获/启动边界的负对照证明映射目录身份，再在 CPU admission 时使用同一
resolver 生成独立宿主路径快照，避免后台线程访问可变 VM context。尚未实施或声称
宿主程序/嵌套 worker 映射完成，也不把原版明确的 host COMSPEC 变成启动补偿。
## 多 VM 宿主启动目录：实际准备边界的修复与局部验证

新增 launch-directory.c 链接真实 mvdm_command_launch.c 以及实际 guest_fs/resolver，
仅环境转换委托与最终 owned-request 委托为观察接口。原实现：无映射 C:/WORK
通过；配置 C 后仍交出 C:/WORK，映射断言失败。原失败二进制保存在证据 before.exe。
证据根 build/private-drives/launch-directory-db03af2fb6c044aca611172f30bc05bc，
由 boundary-audit/latest-launch-directory.txt 定位。

实现：ntvdm_command_launch_prepare_guest 在 CPU admission 中选取 context，沿已有
统一 resolver 解析 OEM guest 目录，验证目录，再生成 ANSI owned-request 输入。
无映射保留原转换；选择错误/失效目录原样报错，不提交请求、不回退宿主盘。
该 helper 不解析任意命令参数，也不更改宿主 COMSPEC 或复制任何运行文件。
executor 接收到独立字符串，不在后台线程重新选择 VM。

build4/5/6 /W4 /WX 通过。mapped4 按实际目录 volume/file ID 通过；nomap4 通过；
reject4 为 error5/prepares0；missing4 为 error2/prepares0。初次修复后的字符串
断言曾失败，因为 resolver 返回 GLOBALROOT 固定卷路径而非 O: 别名，原记录保留。
测试改成目录身份核对，不改产品路径来满足字符串比较。spawn 测试把捕获到的
目录直接交 CreateProcessA，独立子进程检查自己的当前目录身份，child exit0。
它证明原生创建接受此目录，不等于完整 run16/COMMAND 交接已验证。
原 command_guest_launch.c 54 项编码、环境/流委托与失败断言全通过；其 CMake
登记补入现在实际需要的 guest_fs 三个实现。affected worker 编译链接退出0。
首轮 fixture 因漏包含 native RTL 类型头而编译失败，补齐头后通过，失败日志保留。

注意：这次产品修改晚于固定 runtime28。缓存 worker 与其 link map 已更新，不能用
当前缓存 map 解释 runtime28；此前复制的 query-map/runtime28.map 仍属于旧包。
未暂存/发布新包，也未用 runtime28 的 DOS/Windows 结果冒认此修改验证。
仍需补完整宿主启动、程序映像路径、原单任务 COMMAND 分支和嵌套 worker 证据。
## runtime29：真实 DOS 执行映射内宿主程序的负对照

包含上一节目录修复的缓存 worker 已独立打包 runtime29，coherent staging 通过。
新增自主编写 native-launch.c/.asm 与 build-native-launch.cmd；run-dos.ps1 的
NativeLaunchCheck 只在隔离映射根放 HOST.EXE、建立 WORK。DOS 探针 INT21/4B 执行
C:/HOST.EXE，要求返回42、原生子程序在当前目录写 NATIVE-CWD-OK，再由 DOS 写
DOS-MAP-OK/exit37。返回状态另存 EXECSTAT.BIN，不仅凭内部进程退出认定成功。
测试明确要求宿主 C:/HOST.EXE 和 C:/WORK 不存在；本轮也核验不存在。

runtime29：dos-d79795783d1e4bf49c6d2442485ff80d，runner1、guest exit49。
EXECSTAT.BIN=02-00-03-72，即 INT21 EXEC AX2/CF1；映射根中 HOST.EXE 存在且已
记录哈希（86016字节），没有原生或 DOS 成功标记。worker 已退出，隔离 stage 已
删除。证据在 launch-directory 根的 native-build、stage、native-dos29 记录。
这证明上一节 CPU directory 修复未完成整个启动链，不证明具体哪次打开首先失败。

源码显示 cmdCheckBinary 先对 guest 名调用 GetBinaryType，随后才形成 /z 命令；
公共原分类路径 base_classifier_path.c 直接执行 native RTL DOS->NT 转换。
run16 自身还会用 common_resolve_application 在宿主命名空间解析程序名。因此后续
需核实选中 cmdexec 对象的分类绑定、给 guest 分类入口接入共同 resolver，再验证
已分类程序名跨请求/launcher 的身份。不能把任意 shell tail 参数当文件名全局替换，
也不能让 run16 全局套用 guest 映射而破坏它自身的宿主包资源和 host COMSPEC。
当前仍未宣称宿主程序、嵌套 worker 或映射目标缺文件的失败链路全部完成。
## runtime30：接通 guest 程序分类，继续暴露启动交接缺口

实际 cmdexec.obj 原为 __imp__GetBinaryTypeA@8，并非原 OpenNT 分类器。因此没有
修改共用 base_classifier_path 或 run16 的宿主分类。cmdexec.c 仅增加3行绑定，
GetBinaryType -> compat_fs_GetBinaryTypeA；公共 guest_fs 负责编码/选 context，
guest_files 经同一 resolver 后调用原生 GetBinaryTypeW，类型策略不变。
新对象引用 _compat_fs_GetBinaryTypeA@8，记录 classifier-object.txt。

guest-paths 原生全套通过（classifier-paths.*）：复制本测试 EXE 到映射根，原生
C:/N64CLASS.EXE 查询失败，guest A 查询识别32位；删除后 W 查询失败且不改输出，
解绑后原生自身路径分类通过。/W4 /WX 编译通过；affected worker 构建/链接和固定
runtime30 coherent staging 通过。共享层没有新增路径例外或文件供应。

同一真实 DOS NativeLaunchCheck：
- runtime29 原结果 EXEC AX2/CF1。
- runtime30 dos-01b57296c2ad4954b36a9c3dabdf39c1：EXECSTAT=00-3E-02-72，CF0，
  guest49，没有 HOST.OK/RESULT.TXT。
- 仅增强探针保留 AH4D 返回（状态文件从4增至6字节）后，runtime30
  dos-0d9f7d5b66fa4ff994401f435102996f：00-3E-02-72-0B-00，CF0、子程序返回11，
  guest49，仍无成功标记。不能把8位11解释为确定的完整宿主错误267或11。
两次隔离 stage 已清理、宿主 C:/HOST.EXE/C:/WORK 不存在，cleanup-observation 留证。

结论：分类绑定使真实 EXEC 越过先前失败点，整条链仍失败。上一节只修多 VM 的
prepare_guest 目录；原单任务 cmdCreateProcess 还从环境取得目录，再由启动绑定
交 run16。下一步核对 CPU 捕获阶段到该分支的目录/程序名快照，不能在后台线程
重新借用 VM 上下文，也不能对整段 shell 命令盲目替换。旧包 Windows 通过记录
不覆盖 runtime30，此包尚未完成 Windows/嵌套及交付验收。
## 最新核对：撤销启动补偿与当前未验收边界

再次搜索 src、tools、test：guest_boot_media、guest_boot_shell、
compat_host_file_create_oem、compat_host_fs_open、ntsrv_private_drives、
host_resources、prewarm 均无残留。运行时缺文件不自动补齐、不改 SHELL、
不按 NTDOS 文件名绕过映射。显式供应文件的测试夹具不属于产品行为。

runtime30 的 dos-8e87e8dc0e0d4763a6d482f654722354 只读快照取得完整
_dwExitCode32=267（ERROR_DIRECTORY）；此前 AH4D 的11只是低8位。
当前源码已将单任务目录也通过共享 resolver 在 CPU 捕获阶段转换，
启动线程使用请求持有的目录副本；不增加文件名例外或自动供应。
capture-directory-worker.exit=0 表示 affected worker 编译链接通过。
此后源码尚未完成运行时验证，不计为 DOS 宿主程序启动成功；程序名
跨 launcher 的映射和请求生命周期仍需验证。此前包的成功证据不覆盖此改动。

## runtime31：单任务目录快照验证及下一失败边界

共享目录转换新增单任务 CPU 捕获入口，状态持有 ANSI 目录副本；完成、取消、
上下文 teardown 释放。原 no-map 仍使用原目录传递，不增加 guest 文件补偿。
捕获测试链接首次缺少未调用的 launch_prepare delegate；测试补入一旦误调用
立即失败的 delegate 后构建通过（capture-build2）。不是产品链接失败。
原生测试：无映射167项、映射176项、原启动组合54项通过。映射测试验证改变
上下文 cwd、解绑并释放映射后，捕获目录仍保留；finish 后不可再访问。
日志见 launch-directory-db03af2fb6c044aca611172f30bc05bc/capture-*.log。

独立 runtime31 coherent staging 通过。首次 dos-842d358289344fc592b6da7554eefbeb
观测 map 路径写错，快照失败，此轮不作为产品失败诊断。修正为实际
ntvdm.exe.map 并保留 runtime31.map 后，dos-98b664720bdd4626a91ce8ca35237fac
快照成功：_dwExitCode32=1，原267未重现；仍未产生 HOST.OK/RESULT.TXT，
真实 DOS 启动用例失败。此结果只证明失败阶段/返回改变，不证明整个启动
或映射目录使用都已验收。程序名到 run16 的 guest/native 边界仍待落实。
三个最近 DOS 目录均补写 cleanup-observation，保留失败与观测错误原始记录。

## runtime31：程序名交接的真实运行对照

源码链：cmdCheckBinary 已用映射分类，但原 /z 尾仍包含 guest 程序名；
opennt_command_launch_vdm_child 原样交 run16。run16 的 common_resolve_application
和分类使用宿主文件系统；失败会选择既有 COMSPEC 分支。仅凭返回1不等于
证明具体 shell 错误，但该链没有转换 guest 可执行文件名。

新增明确标注的测试对照 NativeLaunchHostPathControl（无产品改动）：同一 helper
位于映射目标内，通过未映射 O 盘的完整路径指定；C:/WORK 和所有结果文件仍
经过 C 映射。runtime31 dos-9a14f25552dc46cba109dcc6c2c6ce90 通过：
EXECSTAT=00-3E-02-72-2A-00，CF0 / DOS AH4D=42；WORK/HOST.OK=NATIVE-CWD-OK，
RESULT.TXT=DOS-MAP-OK，observer退出37。worker内部退出FF单独保留，不与guest返回混淆。
与同包 C:/HOST.EXE 失败对照，支持目录和其余 native-child链可用、程序名交接缺失。
这不是将绕过映射的路径作为产品修复；仅测试显式输入对照。

下一实现边界须同时覆盖单任务 capture 和多VM prepare_guest：在 CPU admission
取得独立请求的映射后 image 身份，沿请求交给启动线程，不能后台重新选 VM。
NONE 是直接程序；EXECUTE 与 INTERACTIVE 的宿主 COMSPEC 身份来自原明确分支，
不能按标点猜测 shell、盲改参数或把 host COMSPEC 放入 guest 映射。image 搜索
还需保持相对路径、扩展名、PATH、引号与未映射路径语义。此处尚未实现或验收。

## 程序名修复基础：复用已有搜索算法（尚未接入启动）

common_resolve_application_in 现在接受显式 probe/context 和 PATH读取回调；
原生 common_resolve_application 通过原 Win32 查询复用同一目录优先、扩展名、
PATH、引号、驱动相对路径算法。新增负对照证明 scope拒绝不会访问宿主同名文件，
明确路径失败不搜 PATH。原 application-search-test 和新增断言通过，日志
boundary-audit/application-scope-test.*；仅 x86 构建测试，未发布新 runtime。

新 guest_application.c 是 CPU admission 的同步适配：显式映射context和捕获的
PATH，候选经同一个 guest_drives_resolve 后验证文件，返回 native路径；不选 VM，
不读宿主 PATH，不另写搜索算法。build-application.cmd /W4 /WX通过；真实映射
目录的 explicit/PATH/extension/missing测试通过，路径见
boundary-audit/guest-application-test.path。当前尚未挂接单任务/多VM启动请求，
不能将它称为运行时修复，runtime31正反对照仍是最新真实启动证据。

额外失败保留：该fixture第一次用 .NET UTF8编码写INI带BOM，映射context打开后
C:/WORK选择失败；同内容ASCII重试通过。utf8-bom-input.ini与test.exit1保留，
不是产品修复。当前INI读取需进一步核实UTF8 BOM是否使节名被忽略；目标要求
不能将有效意图的映射配置静默当作无配置并暴露宿主同名盘。编码处理尚未完成。

## INI BOM：明确失败，不将不可读配置当作缺省映射

guest_drives_open 在已有独占写保护的配置句柄上读取前4字节。Windows profile
读取不支持的 UTF8 BOM、UTF16BE、UTF32LE/BE BOM 返回1113且output保持NULL。
不修改配置、不建立临时文件、不改写宿主盘符，也不新增第二套INI解析器。
支持格式仍为 ANSI/UTF16LE；未声称支持UTF8。worker现有错误路径在绑定
guest_fs/context之前退出（mvdm_standalone_worker.c 的映射初始化分支）。

build-application /W4 /WX通过。application-map原夹具新增编码文件和结果：
ASCII与UTF16LE映射查找通过；上述4类BOM均返回1113、无上下文。先前UTF8
忽略映射的失败仍保留为修改前证据。guest-application-test.path指向该目录。
完整guest-paths在受限令牌下首轮于SUBST原生命名空间检查失败183；无源码
变化后用原生令牌运行独立目录通过（ini-paths-native-test.path），含文件/目录/
枚举、实例、临时文件、私有SUBST、卷、失效目标与不回退断言。受限失败
ini-paths-test.path保留，不冒认产品修复。此轮没有新的真实DOS启动包验收。

本轮 affected worker 构建链接通过：boundary-audit/ini-worker-build.exit=0；
未生成新发布包，不能将 runtime31 的启动结果用于这份新源码。

## runtime32：真正的 guest C:/HOST.EXE 启动和恢复通过

共同 guest_application_command 只处理明确的直接程序分支，解析 argv0、用复用的
搜索算法和共享映射解析器寻找文件；给 native image 加引号后原样附回参数尾。
ntvdm_command_prepare_image 在 CPU 上选context，使用捕获的 OEM command/PATH，
输出请求自有 ANSI副本。多VM prepare_guest 在service NONE调用；单任务通过
服务表prepare_launch在cmdExec32创建线程之前调用。原镜像增量1点+1/-1；
失败进入原线程创建失败的abort/return清理。服务表新增必需回调，未改变BOP ABI。
INTERACTIVE/EXECUTE仍按原分支处理COMSPEC，不猜shell、不映射任意参数。

单任务state持有host_command，CreateProcess适配取其副本；finish/teardown释放。
无映射时返回空副本并保留原命令。捕获测试169 no-map / 189 mapped断言通过，
覆盖缺程序错误、COMSPEC不改写、上下文释放后副本有效和finish清空；原54项
launch composition通过。guest_application的引号、原参数尾、PATH和缺失负例通过。
日志见guest-application-test.path目录。affected worker最终构建通过；runtime32
coherent staging通过，boundary-audit/runtime32.map固定保存。

真实DOS：dos-a05e2133653b4fb682cfd12f54c3c4ac，NativeLaunchCheck + snapshot，
不是HostPathControl。C:/HOST.EXE仅在映射根存在，C:/WORK也仅在映射中存在。
完整_dwExitCode32=42；EXECSTAT=00-3E-02-72-2A-00（CF0、DOS AH4D42）；
WORK/HOST.OK=NATIVE-CWD-OK；RESULT.TXT=DOS-MAP-OK；observer退出37。
故此用例不仅宿主程序结束，也证明DOS调用恢复、读取返回值、写结果并退出。
隔离stage已清理；宿主C:/HOST.EXE与C:/WORK仍不存在。runtime31同guest路径
返回1失败、同文件未映射路径成功的对照保留，不抹去历史失败。

范围：多VM接入已有源码和编译证据，但还需本包真实多VM启动/生命周期证据；
尚未验证新包Win31/Win95、嵌套worker及全部交付门禁。执行shell语义、批处理、
长路径/多字节和各类引号边界仍需针对性审计，不能将本单例扩成完整验收。

同包runtime32普通映射DOS回归通过：dos-b1fd4507c1984562be8199c15b14599f；
无映射回归通过：dos-69d0ebbb816a4d468ab7c03173be451e。日志见
boundary-audit/runtime32-mapped.* 和 runtime32-nomap.*。

## runtime32：双VM映射回归与直接程序请求准备对照

未修改产品源码/包，Win31增强模式 VmPair+InstanceDriver+ExecParent 两种完成
顺序均通过：A先完成 win31-28457be1454d4929becf6e6350dfeff3；B先完成
win31-8875ea6a4d5b42f1978437fd3d3b38ba。每轮同一worker内VM2/3的RUN和END
身份一致，两份RET=OK，runner在第一份RET之前保持另一VM未释放，最终matrix
normalExit通过。Windows复制输入哈希、组件包身份、进程、快照保留；两处隔离
stage和安装副本均补cleanup-observation。此用例执行DOS子程序，不是并发native
程序启动验收，不能据它宣称新的多VM image分支已经运行时完成。

launch-directory fixture补直接请求三种模式：direct（引号明确路径）、direct-path
（捕获的guest PATH）、direct-missing。调用真实prepare_guest；成功在delegate
按文件对象身份核对映射APP、核对原样尾部 /keep C:/DATA；缺失返回2且prepares=0。
三种均通过，日志在guest-application-test.path目录multivm-*.out/.exit。此处delegate
替代实际子程序创建，严格限定为请求准备边界证据。另补真实host C:/Windows/
System32/cmd.exe存在但映射目标无该文件的负对照，返回FILE_NOT_FOUND、无输出
命令，证明直接分支不借用宿主同名文件。原始host-path control仅作为历史诊断。

同包Win95映射Win16文件回归通过：win95-5af688534a9a44e98be8512166dcaf9b，
guest-result=WIN31-MAP-OK，source-unchanged=PASS。退出分类明确为
normalExit=false、knownExitOne=true，沿用该矩阵既有接受边界，不能称为正常
Windows退出或完整生命周期验收。未运行并发native启动；后续须独立补证。

## runtime32 concurrent native pair：新增用例尚未进入请求阶段

新增NativePair模式只改变测试输入/驱动安装，不改产品源码。两份guest各设C:/A、
C:/B，私有Z写OWN.TXT，查询既有VxD API9，再BOP54:08提交C:/HOST.EXE A/B。
宿主helper验证当前目录中的role，HOST.RUN后等HOST.GO，再写HOST.END返回42。
runner必须等两宿主就绪才释放第一位，第一位guest END+父进程RET后才释放第二位。
独立native-pair.c /W4 /WX编译通过。此设计尚无通过证据。

首轮win31-0782222272eb41b9bb763cbabbed3f4d失败A.ERR：A.RUN与OWN.TXT存在，
无HOST.RUN。补阶段记录后win31-6fb980ff76cd44bfb2dcd85ba30b0a03再次失败，
A.DBG=01-00-00-00-00-00-00-00-46-72，阶段1表示INT2F1684的ES:DI为空；
未取到API9，未发BOP，更没有宿主启动。不能归因image mapping或并发恢复。

随后改用项目已有prepare-guest-ini Drivers流程。win31-c6c1909484764e5e82212827cf857c18
在准备时失败，CMD COPY不接受传入的混合路径；输入改为Resolve-Path原生路径后
win31-9ecdd02e12a94fb0bbf3f13b1fa8637b完成准备但同样stage1失败。标准配置中
INSIGNIA先于NTVDM64，驱动源/安装哈希一致；仍没有成功API入口。保留全部失败，
未修改驱动/worker以迁就新夹具。正在用既有verify-win31-identity ProductionNative
同包同驱动作无映射基线对照，输出位置见boundary-audit/native-pair-control.path。

既有ProductionNative基线已完成且通过（native-pair-control.path）：同runtime32、
同assets驱动、无INI映射，两个VM不同identity/generation，320次callback的栈/
寄存器/flags检查通过；两VM 54:08 AH0/AH1通过，Windows正常退出，原安装哈希
不变。不是映射native并发验收。对比基线driver-profile和新用例SYSTEM.INI，
标准驱动顺序相同，文本差异仅新用例PagingFile迁到owned安装。下一对照应把
同一已通过identity协议放到C映射下，区分mapping状态与新DOS父子执行输入；
不能把无映射成功直接外推到映射场景，也不应无证据修改VxD。

## 沿用既有生产VxD协议：映射直接程序双VM A先完成通过

新控制根见 boundary-audit/mapped-identity-control.path。复制固定runtime32到package，
显式INI C=<control>/drivec；首先使用既有identity-only协议运行，双VM API与320次
回调/现场检查通过，Windows正常退出。该协议输入区别于仍失败的NativePair，
没有修改VxD或产品代码，也不把NativePair入口失败解释成映射根因。

verify-win31-identity增加显式GuestOrderedImage测试参数；使用原ordered-command.c
helper（/W4 /WX编译），测试供应者将同一helper复制到映射根HOST.EXE，宿主
C:/HOST.EXE不存在。首次ordered-A混合AH0、AH1和54:0A超时，无normalExit；
原始失败保留，不能据此说某一shell分支已被定位修复。随后增加明确DirectImageOnly
模式，只在ProductionNative+GuestOrderedImage下选择AH0，并将expectedContinuations
设为1、输出说明shell未测。其他原模式不变，所有shell语义仍为后续独立验证范围。

control/direct-A通过：暂存包实际INI保存在runtime/386-dosonly0.effective-drives.ini；
两VM调用C:/HOST.EXE，helper先互相确认已运行，再让A退出，B等待A进程结束；
guest检查原返回37/38、寄存器/栈/flags，continuationCount=1且errors=0，
Windows normalExit=true，原安装哈希不变。原生程序排序机制只等待第一宿主进程
结束，不等待第一guest恢复，所以不等同于更强的“B保持等待直到A guest恢复”。
反向顺序另测，不能提前计通过。无自动产品媒体/filename例外/宿主盘回退。

反向control/direct-B同包同helper也通过：normalExit=true，两VM各160次callback
errors=0，continuationCount=1/errors=0，原安装不变。direct-A实际VMM handle分别
2156044288/generation3、2155388928/generation2，完整各轮记录见runtime/vm-pair.json，
不要与旧NIDDB DOS VM编号2/3混淆。test、ordered-A失败轮、direct-A/B的stage与
安装副本均检查不存在并写cleanup-observation；宿主C:/HOST.EXE仍不存在。
两轮直接映射程序通过不覆盖shell或更严格guest恢复前另一宿主仍等待的条件。

## Strict guest-restoration ordering on runtime32

The owned ordered-command fixture now supports guest-resume mode. Both native
processes enter the existing rendezvous. The second observes the first process
terminate with its expected exit code, then waits up to 60 seconds for a role
byte written by that guest after continuation_case checks the restored CPU
frame and native return value. The verifier additionally requires both role
files and the existing VM result checks. No product code or runtime package
was changed. New slot binding was initially missing; resume-A stopped before
Windows launch. Its failure is retained, and the slot was registered before a
fresh run.

Evidence root: build/private-drives/mapped-identity-03f159f9b1104678b75dbb8015415d96.
resume-A2 passes: ACK-A.OK=A and ACK-B.OK=B, each continuationCount=1 and
continuationErrors=0, 320 callback checks, distinct VMM identities/generations,
normal Windows exit and unchanged original installation. Owned install
O:/tmp/p32ak2A is absent after cleanup. This strengthens direct mapped image
AH0 evidence beyond native-process termination order. Reverse order is pending;
shell semantics, mapped multi-VM native cwd and full lifecycle coverage remain
unproved. Earlier direct-A/B receipts identify the earlier helper hash; the
new resume-A2.process.json records this revised helper's hash.

Reverse resume-B also passes on the same runtime32 and helper hash: both role acknowledgments, zero continuation/callback errors, normal Windows exit and unchanged original bytes. O:/tmp/p32ackB is absent after cleanup. Both strict completion orders are now evidenced; this does not establish shell or general VM lifecycle coverage.

## Mapped native working-directory runtime control

The existing identity runner now accepts explicit native guest/backing directory
roots with GuestResumeOrder. Caller-supplied VA/VB contain role-specific OWN.TXT.
The helper opens that relative file, verifies its current directory's volume
serial and file ID against EXPECTED_CWD, and writes relative CWD.OK. The runner
checks backing markers in addition to strict guest resumption and VM frames.
This changes only authored fixtures, not runtime32 or product startup behavior.

Under the same mapped-identity evidence root, cwd-A reached normal Windows exit
and both backing CWD.OK files, but verification failed because the initial test
compared O: spelling against the resolver's GLOBALROOT device spelling. That
failed test is retained. Revised fixture uses directory identity, not string
rewriting. cwd-negative/result.json confirms a deliberately different expected
directory returns116 and produces no success marker. The revised cwd-A2 runtime
is pending at this entry. README describes fixture inputs; directories are
explicitly supplied, no guest runtime media are synthesized.

Revised cwd-A2 passes on fixed runtime32: each native program validates its own mapped C:/CWD2/VA or VB by directory identity and relative OWN.TXT, writes CWD-A/B.OK with DIRECTORY-ID-OK, both guest acknowledgments pass, each continuationCount=1/errors=0, all 320 callbacks pass, and Windows exits normally. Original installation bytes unchanged; O:/tmp/p32cwd2 removed. This proves mapped native cwd plus concurrent guest restoration for this A-first run; reverse mapped-cwd order and broader shell/lifecycle gates are not implied.

Reverse mapped-cwd run cwd-B also passes with the unchanged revised helper: C:/CWD3/VA and VB have correct role and DIRECTORY-ID-OK markers; both continuation checks and guest acknowledgments pass; Windows normal exit and original hashes pass. O:/tmp/p32cwdB removed. Thus both native mapped-cwd completion orders are evidenced on runtime32. Next shell-A deliberately uses the short host O: fixture path under ProductionNative AH0/AH1 while guest C remains mapped; it tests retained host COMSPEC semantics, not translation of shell arguments.

## Retained host shell namespace under active guest mapping

Same runtime32 shell-A passes ProductionNative AH0/AH1 in both VMs using the explicitly supplied O:/tmp/p32shlA/PATCH/ORDER.EXE. The preserved effective INI still maps guest C to the owned drivec directory. Each guest records continuationCount=2/errors=0; 320 callback checks pass, Windows normal exit and original installation hashes pass, and the owned installation is removed. This validates real host COMSPEC execution without redirecting host drive C; it is not a claim that shell command tails or native programs see guest drive mappings. The earlier ordered-A mixed guest-C image run remains a timeout, not retroactively fixed. Interactive54:0A, shell syntax/quoting breadth and nested worker boundaries remain pending.

## Nested worker boundary investigation (not accepted)

runtime32 nested-A enables existing RealCommand/NestedCommand/ReentrantCommand
with ordered native AH0/AH1 controls and interactive provider stimulus
`command /c cmd /c mem`, then exit. The INI still maps guest C. Windows starts
in enhanced mode, but normalExit=false and the matrix fails. Original bytes
and owned-copy cleanup pass. This does not localize the failure or prove nested
mapping, nor does injected provider input constitute physical keyboard evidence.

The runner previously discarded guest .BIN/.TXT when matrix failure preceded
normal result parsing. It now preserves these authored files in finally before
owned-install cleanup. No runtime product source changes. A no-mapping control
uses runtime32 after comparing all mapped-package files except ntvdm64.ini;
its process and arguments are in nested-none.process.json. Result pending.
A successful MEM chain alone will not establish mapped file reads in an inner
worker; a distinct mapped-only file witness remains required.

No-map nested-none also fails. Its observer reports result=exited, exit=0xc00000fd (stack overflow), not merely a still-running timeout; Windows normalExit=false. Only VMLOAD.BIN is retained; A/B completion files are absent. This establishes the same reentrant fixture is not passing even without mappings on this package; mapping is not a demonstrated cause. Original installation hashes and owned-copy cleanup pass. Next diagnose the failing interactive/nested boundary before claiming nesting support.

The mapped nested-A observer likewise records exited/0xc00000fd. Both failures are confirmed stack-overflow exits, correcting the initial matrix-only description; no claim that mapping caused the crash. The observed process is the console-owning launch target; the exact internal crashing call chain has not yet been captured.

## Correction: interactive fixture package precondition

interactive-none, with no nested command and only intended exit input, also
exits0xc00000fd. Source/document inspection then establishes a test setup error:
RealCommand without ProductionNative/ProductionComspecImage emits diagnostic
BOP54:254 and requires the vm-continuation diagnostic worker for provider input.
The ordinary runtime32 map has neither mvdm_vm_bridge_bop_direct nor
interactive_input/test_cmd_dispatch. Thus nested-A, nested-none and
interactive-none did NOT establish execution of the intended injected command.
Their crashes remain evidence, but are not valid nested acceptance tests and
do not localize a product call chain. The diagnostic-marker mismatch is a
concrete setup defect, not yet an experimentally proven stack-overflow cause.

The runner now rejects that mode unless the staged diagnostic link map contains
the required bridge entry. guard-reject.txt confirms ordinary runtime32 is
rejected before fixture/install creation. ProductionNative prior successes
remain valid: their assembly omits diagnostic markers. A diagnostic worker is
being built via the documented vm-continuation-observer target; no product
startup compensation or stack-size increase has been added.

Diagnostic worker build exit0 and coherent runtime32-diag1 staging pass. diagnostic-stage-identity.json records changed existing system files and diagnostic image/map hashes. Corrected runtime execution remains pending; these build results do not establish nesting or repair the recorded stack overflow.

## Correct diagnostic package: minimal interactive control

runtime32-diag1 diagnostic-interactive passes without mappings: both VMs have
continuationCount=3, continuationErrors=0, all320 callback checks pass, Windows
normal exit and original-file hashes pass. The owned p32dint install is removed.
This run actually includes diagnostic input injection (trace retained), unlike
the earlier ordinary-package setup errors. It does not establish physical
keyboard behavior or mapped nested-worker file access. Diagnostic-nested now
runs the documented reentrant command chain on this package.

A new authored nested-map.asm/NESTCHK.COM is compiled, not yet runtime accepted.
It reads exactly NESTED-MAP from C:/NESTED.TXT, writes role-specific C:/NESTA.OK
or NESTB.OK, and exits37/38. Failures use51/52/53. Its purpose is an inner DOS
mapping witness; no automatic runtime media or host namespace fallback exists.

Diagnostic-nested now passes the actual reentrant command /c cmd /c mem chain on runtime32-diag1 without mappings. Both guest transcript checks, three continuations per VM with zero errors, 320 callback checks, normal Windows exit and original hashes pass. Owned O:/tmp/p32dnst is absent. This validates the corrected test chain; the mapped-only inner file witness is still unintegrated/unrun, so nested mapping isolation remains unproved.

## Inner mapped-file test integration

NestedMapImage/NestedMapRoot now connect NESTCHK.COM to the diagnostic input
provider: host shell runs COMMAND /c NESTCHK %ROLE%, reports ERRORLEVEL, then
exits. Verifier requires role-specific mapped writes, returned37/38 and existing
outer guest frame/normal-exit checks. NestedMapMissing instead requires51 and
no success text/files. Host C marker paths must be absent. The test deliberately
does not parse/translate arbitrary shell tails in product code.

vm-continuation-observer rebuild and coherent runtime32-diag2 staging pass.
The first CMD package copy rejected a mixed-slash path before guest launch;
normalizing its input fixed preparation. nested-map.process.json records the
actual mapped test arguments, diagnostic image and probe hashes. Runtime
result pending. The ordinary runtime32 package remains untouched.

nested-map runtime completed with normal Windows exit, three successful outer
continuations per VM, and correct NESTA.OK/NESTB.OK under the mapped backing
root. However acceptance FAILS: A's saved guest transcript shows NESTED-MAP-A
followed by NESTED-RC=0, not37. The actual command was COMMAND /c NESTCHK %ROLE%.
Both markers demonstrate inner mapped read/write, but host-shell exit propagation
is not proved. This is not a full pass. Do not lower the required exit codes.
Next isolate the extra COMMAND /c layer by executing NESTCHK directly from the
host shell; that still creates a nested DOS worker. Retain this deeper-wrapper
case as a separate return-propagation failure. No product workaround is added.

NestedMapDirect is a separate diagnostic input variant: host shell executes
NESTCHK %ROLE% directly, reports ERRORLEVEL and exits. The original COMMAND /c
variant remains unchanged. Same probe hash and expected37/38 are retained.
The diagnostic rebuild and coherent runtime32-diag3 staging pass; the package
has an explicitly supplied fresh mapped directory. nested-direct.process.json
records the run. No production return-code policy or stack size was changed.

nested-direct first run produced both mapped markers and guest transcripts
NESTED-RC=37/38, with normal Windows exit. It failed the outer continuation
assertion because the original interactive case expects0, whereas bare EXIT
propagates CMD's current errorlevel. This distinguishes direct propagation
from the COMMAND /c wrapper case (which returned0 at the intermediate shell).
The direct-case DOS witness now requires37/38 through the outer BOP return too;
missing-input direct control requires51. This retains full CPU frame checks
and does not reset shell errorlevel or change product behavior. Fresh
nested-direct2 is running with unchanged diagnostic worker/probe binaries.

nested-direct2 passes complete direct nested acceptance on diagnostic runtime32-diag3:
inner mapped reads/writes, host-shell37/38, matching outer BOP37/38 with full
frame checks, three continuations per VM/errors0, 320 callback checks, normal
Windows exit and unchanged original installation. NESTA/B.OK and transcripts
are retained; owned p32nd2 is removed. The COMMAND /c intermediate return0
case remains separate unresolved evidence. Negative same-image/probe run
nested-negative uses an empty [Drives] section; its sentinel exists only in an
unmounted test directory and requires51 through inner shell and outer BOP,
with no success files. That negative runtime is pending at this entry.

Same-image/probe nested-negative PASS: empty [Drives], both inner programs return51 through shell and outer BOP, no success markers, all three guest continuations/errors0 and320 callbacks pass, Windows normal exit and original-file invariance pass. Owned p32nneg removed; host C sentinel/result paths remain absent. This positive/negative pair establishes configured mapping use by the direct inner DOS path, not general shell-tail translation, different-package worker isolation or the unresolved COMMAND /c return case.

## Current production package lifecycle and independent workers

Runtime32 managed cancellation passes dos-900c5af8ba5c4c92a2d7abe2aabaa36b:
SUBST readiness observed, management targets the pinned exact-stage worker,
worker exits before test scope cleanup, guest completion is false, host Z stays
absent, and original guest temp cleanup has no residual. This is managed
cancellation evidence, not arbitrary-force-termination coverage.

run-worker-pair.ps1 adds a test-only SubstReleaseGate to the existing DOS runner.
Two fresh package UUIDs reach mapped/private-SUBST readiness concurrently. The
harness pins both exact-stage process handles and records IDs/paths/UUIDs. It
releases A, requires its result and actual worker exit while B remains alive
without a result, then releases B. Each original runner verifies its own mapped
result, guest exit37, worker retirement and physical-stage cleanup. Both pass
in worker-pair/ under the mapped-identity evidence root; host Z remains absent.
The latest-dos pointer is not written by gated runners, avoiding a shared test
output race. No product queue, path exception or process-global map is added.
This establishes two real independent packages concurrently, not general
cross-package nested launch or every forced shutdown case.

Runtime32 force-kill dos-0a76de9a12b94ca493457392ff51fb50 passes: pinned exact-stage worker terminated before scope cleanup, guestCompleted=false, hostZAbsent=true, original temp residual empty. This is a bounded tested case, not a new cleanup workaround. CURRENT was consolidated from chronological stale pending claims into current boundary evidence and explicit remaining acceptance; full prior text retained in build/private-drives/boundary-audit/current-before-lifecycle-consolidation.md.

After lifecycle status consolidation, tools/governance/Verify-DocumentationGovernance.ps1 passes (exit0); log: build/private-drives/boundary-audit/lifecycle-doc-governance.log. This is documentation governance only, not source mirror closure, Full regression or delivery.

## Mapped VMM handle-reuse witness

ReuseMapRoot extends the existing ordinary Reuse test. The new DOS VM must
reuse a real previous VMM handle with a newer generation, reject two old
identity operations, consume its own counted completion, then read exactly
REUSE-MAP from C:/REUSE.TXT and write C:/REUSE.OK. A40-byte report adds mapped_ok;
the original unextended36-byte ABI remains unchanged. Host sentinel/output
paths must be absent; the supplied mapped output must be fresh. The controller
still waits for the report file and the verifier requires its exact length.
Mapped-reuse is running against ordinary runtime32, with no product changes.

Mapped-reuse PASS on runtime32: actual reused VMM handle/new generation, two old-generation rejections, one valid counted completion, mapped_ok=1 and REUSE.OK=REUSE-MAP. Original two-VM320 callback checks and Windows normal exit pass; original installation hashes unchanged, p32reuse removed, host C sentinel/output absent. This covers orderly VM retirement and actual handle reuse with new mapping access; it does not cover forced destruction of a VM while its mapped native request is still in flight.

## Forced VM retirement with a mapped native image

The original retirement fixture hardcodes native C:/Windows/System32/cmd.exe,
which cannot be assumed guest-visible when C is mapped. RetireGuestImage now
lets this test explicitly launch supplied C:/HOLD.EXE; the authored helper
writes READY to the unique test marker then remains alive. Existing test-only
retire-vm.asm is built separately as retire.386, never a product release asset.
Build-retire.cmd builds both owned fixtures; hashes are in mapped-retire.process.json.

The first mapped-retire run is diagnostic only for native cleanup: inspection
found matrix native-retirement polling filters cmd.exe, so it cannot prove
HOLD.EXE termination. Correct that filter before acceptance and repeat; do not
claim cleanup from a result produced after scope teardown. Product code is
unchanged. This setup supplies explicit test images, not a runtime-path escape.

mapped-retire first run FAILS: actual observer timeout, A.BIN error=1, no B.BIN.
A's original report is written with error0 before its native call; the later1
means the call returned unexpectedly. Native process startup/readiness is not
proved, so this is not forced-VM cancellation evidence. The test now retains
A's unexpected return EAX/flags in its otherwise unused blocked/rejected fields;
normal success semantics are unchanged. Matrix native-retirement polling now
checks all processes for the unique marker instead of only cmd.exe. Failure
cleanup retains NATIVE.OK and REUSE.BIN too. Next contrast uses the same helper
via explicit host O path to separate launch mapping from fixture mechanics.
Original installation hashes passed and p32ret was removed. No product edits.

retire-host (same helper via explicit host O path, mapping still enabled) fails:
A records EAX=0000000B/flags00003246 and no readiness marker. A read-only exact
runtime32 worker snapshot shows legacy _dwExitCode32=0, so it does not justify
interpreting the low byte as full267. Standalone helper control proves READY
then continued liveness and records the identical image hash. retire-none,
with mappings absent, also currently records EAX0B and no readiness.

Source inspection finds a concrete fixture contract violation:
copy_guest_command scans for CR and returns ERROR_BAD_FORMAT(11) if absent.
The retirement bound command and dos-reuse's literal native command end only
in NUL. The ordinary ordered-command tests include CR. Repair the authored
fixture/binder to provide CR; do not change product parsing or map fallback.
A corrected runtime test is still required before claiming this cause fixed.

retire-none also terminates by observer timeout with A return0B and no readiness. The authored retirement command now appends CR; the path binder permits CR for the designated native-command slot; dos-reuse's literal native command also uses CR. Product parsing is unchanged. mapped-retire2 is the corrected mapped-image rerun, with all-process unique-marker cleanup observation enabled.

## Mapping-focused coverage reconciliation

Owner asks why drive mapping concerns DOS VMs. Scope is filesystem correctness,
per-instance directory/SUBST isolation and owned-resource lifetime; do not
expand this into reacceptance/redesign of all VxD/input/cancellation behavior.
Previously gathered evidence is retained with its actual scope.

The already-started corrected mapped-retire2 PASSES: READY before forced VM
retirement, A/B errors0, B blocked=1024/rejected=1, no uniquely marked native
processes before cleanup, Windows normal exit, original hashes unchanged,
p32ret2 removed. Missing-CR fixture failures remain controls, not product defects.

Current-source guest-paths rebuild and full suite pass; fresh root is recorded
in boundary-audit/core-final.path with adjacent log/exit. Runtime32 actual DOS
LFN passes dos-8482230b71cb4882aa10395d0923d9d0; added-drive/DPB passes
dos-200866b00c38402092d390d803539ab0; invalid-target fails as expected without
guest completion in dos-0a1642140a54407d983d97e8957de69e. Each runner records
worker retirement and isolated stage cleanup. These reconcile core interface
coverage to the current ordinary package, without claiming Full/delivery.

## Delivery build reconciliation

The mvdm-host README had accidental CRLF conversion of its whole body; restored
its original LF while preserving the12 added lines (diff now12/0). No original
mirror source bytes were normalized. Searches of src/tools/test find none of
the withdrawn boot-media/shell, host-open escape, prewarm or device-map helpers.
The source/build inventory (48 files, raw SHA256) is recorded at
boundary-audit/delivery-source-inventory.json.

final-cached-build.cmd completes tools/build.cmd (native components and x86
worker/WOW32) plus the ordinary ntvdm.exe target with exit0. Shared application
search required rebuilding run16. Coherent runtime33 staging passes; comparing
InputSha256 manifests shows only run16.exe changed versus runtime32 (package
identity rewrites are not misreported as source changes). Record:
boundary-audit/runtime33-input-changes.json. No shared publication performed.

runtime33 actual mapped native-launch test passes dos-30dc27c9aa96483d9edb6f08bcc9e514;
no-map control passes dos-67987bf974464e83801431efe731c799. Their process receipts
and logs are boundary-audit/runtime33-native.* and runtime33-nomap.*. These are
new-package targeted results, not a Full pass. Broader runtime32 evidence stays
labelled runtime32; remaining final coverage/governance/delivery is not closed.

## Runtime33 DOS long-filename reconciliation

The final staged runtime33 also passes the actual DOS DRVLFIO.COM case in
build/private-drives/dos-3dd7348ea9424ea29dabf82fc54481b7. Invocation:
run-dos.ps1 -PackageRoot build/private-drives/runtime33 -SkipBuild
-FreshPackageIdentity -LfnFileCheck. Owned-process command/start/exit and logs
are boundary-audit/runtime33-lfn.*. result.json records passed=true,
guestFile=true, workerExitObserved=true and observerExit=0. The runner checks
DOS exit37 and exact DOS-MAP-OK output after mapped LFN file/directory,
rename/attributes/enumeration/delete operations. No runtime files were mirrored.
This is final-package targeted filesystem evidence, not Full acceptance.

Owner scope clarification: drive mapping changes guest pathname resolution
and isolated directory state; general VM scheduling, VxD, input and host-child
cancellation redesign are not new requirements of this feature. Previously
recorded lifecycle observations retain their stated scope.

## Final regression preparation and source recheck

full-prerequisites.cmd stopped with exit2 before compilation because the
win101-control-fixtures entrypoint requires its existing worker cache as a
third argument. Corrected full-prerequisites2.cmd supplies that cache and
completes control fixtures, guest-command, observation-tools and version
negatives with exit0. Both attempts and their process receipts are retained
in build/private-drives/boundary-audit; the failed preparation is not a
product test failure.

prepare-verification.cmd creates verification-inputs33 from the exact staged
runtime33 component files plus current control fixtures, exit0. Control runs
through the unmodified Invoke-ProductVerification.ps1 entrypoint, using
runtime33 and private physical staging. run-control33.ps1 and control33.*
retain its invocation/process record; verification33-control records each
gate. The run is not yet declared complete by this entry.

runtime33-source-recheck.json compares all48 source/build inventory hashes:
zero mismatches. The withdrawn helper-symbol search returns no matches.
final-doc-governance.* records a passing documentation governance check after
correcting obsolete package references in the test README. No shared package
publication, commit, push or Full pass is claimed.

## Control completion and search-layer correction

runtime33 Control completes with exit0: all17 selected gates pass and the
runner confirms an identical13-component package. Exact gate timings,
environment checks, outputs and cleanup records remain in
build/private-drives/verification33-control; boundary-audit/control33.* owns
the process receipt. This is Control, not Full or shared publication.

Final source review found compat/guest_application.c depending on the outer
common/application_search.h, contrary to the B-before-D dependency rule.
The shared candidate ordering/extension/PATH algorithm is now owned by
compat/application_search.c and its compat header. common retains the native
filesystem/PATH provider; guest_application supplies mapped resolution.
No duplicate algorithm, search-order change or host fallback is introduced.
Affected build and fixture compositions explicitly link the inner object;
its compile profile has no mirror or generated BaseSrv header dependency.
Original mirror files are not changed by this correction.

search-layer-build.cmd rebuilds the package and application-search/launch
fixtures, recording the result separately. runtime33 and its successful
Control are pre-correction evidence; they do not validate the changed source.
A new package, affected runtime tests and library dependency verification
remain required. The previous48-file source identity check is historical.

## Search-layer verification and runtime34

search-layer-build.cmd completes the cached product build, then its first
application-search invocation fails on argc==2 because the runner omitted
the required fixture-root argument. No behavior assertion ran in that attempt.
search-layer-tests.cmd supplies a fresh build-owned root: native search checks,
54 guest-launch composition assertions and mapped explicit/PATH/extension/
missing-file isolation pass. The full library checker then stops at unchanged
compat/sb_pcm.c including lib-softpc, which its allowed-root list excludes.
This is retained as a failed full-library check, not waived or relabelled pass.

search-layer-boundary.py invokes the same unmodified verifier on the affected
x86 objects and x64 launcher object: 76 and1 A/B objects respectively pass
compiler-header/build-prerequisite checks. search-layer-stage.cmd stages
coherent runtime34 with exit0. Only run16.exe and ntvdm.exe InputSha256 differ
from runtime33; runtime34-input-changes.json records both old/new values.

runtime34 real DOS mapped native launch passes
build/private-drives/dos-227d58740b374dd4af0e3787fefda9b7; no-map control passes
dos-a698a8ee710c4fdab0b9a48c9d72d18d. Both retain guest result, process exit,
worker retirement and isolated cleanup assertions. Process receipts are
boundary-audit/runtime34-native.* and runtime34-nomap.*. No new Full,
publication or commit is claimed. runtime33 Control remains its own evidence.

## Runtime34 Full preparation

The source inventory is refreshed at boundary-audit/runtime34-source-inventory.json.
prepare-verification34.cmd completes a separate immutable comparison input set.
run-full34.ps1 records the exact planned Full invocation, final runtime34
component overrides and authored guest witness. Historical WOW text comparisons
are copied from the retained t485-s19/p9/completion-full observation set into
build/private-drives/wow-reference; provenance.json records original paths and
identical source/copy SHA256 values for all6 reports. No executable, build or
source input comes from that comparison checkout.

The all-library check failure is in existing compat/sb_pcm.c: its PCM profile
includes lib-softpc and original MVDM headers. Neither sb_pcm.c nor the checker
is modified by this task. Source policy records the earlier owner-directed
SoftPC sound import, but that source admission alone is not a passing library
boundary check. The failure stays distinct from the passing affected-object
checks and is not fixed by broadening the checker allowlist.

## Runtime34 Win31 exit failure and media verification

verification34-win31 uses the production enhanced-mode desktop startup runner
with fullscreen roundtrip and no mapping INI. Guest startup, Program Manager,
enhanced flags and all five window/fullscreen handshake fields pass. The
observer times out at150000ms; matrix-results.json records normalExit=false
and passed=false. The owned installation copy O:/tmp/p34w31 is removed. This
is not a successful Windows gate or evidence that drive mapping caused it.
The same runner is now comparing unchanged runtime33 in a new independent
copy; boundary-audit/runtime33-win31-control.* records its process and inputs.

The runtime34 guest-media check separately passes71 archive/declared host
identities using the original archive manifest and the two retained XP
receipts. Exact invocation, output and exit0 are recorded in
boundary-audit/runtime34-guest-media.*. Configuration is excluded by that
existing check; this does not establish runtime behavior or a Full pass.

## Win31 control and selective remaining gates

runtime33 control terminates with observer exit0xFF after all five roundtrip
handshakes; matrix normalExit=false. runtime34 instead timed out. Both failed
without a mapping INI, so a passing pre-correction baseline is not available;
the different failure modes do not establish a shared cause or exonerate the
change. Both owned guest copies are removed. EXEC.TXT exists in runtime34,
showing the authored DOS witness reached its final key/receipt path; it does
not prove COMMAND or Windows shutdown completed.

Win95's first runtime34 invocation was rejected before preparation because
its proposed copy path differed in length from O:/WINDOWS. The corrected
existing runner uses O:/tmp/d95; runtime34-win95-input2.* retains the active
process receipt. No original installation path or bytes were changed.

The existing ProductVerification runner now accepts optional OnlyGates to
execute outstanding groups without rerunning completed groups. Omitted gates
are not passed; requested-but-unexecuted names fail final validation, requested
names are recorded in timings, and filtered success explicitly says it is not
a complete suite. Default selection is unchanged. PowerShell parsing passes.
run-remaining34.ps1 prepares29 outstanding groups, excluding the media check
already passed and the two separately observed enhanced Windows groups.
It has not yet executed; no Full completion is claimed.

## Runtime34 Win95 gate and outstanding regression run

verification34-win95 completes with runner exit0. All five fullscreen/window
handshake fields pass; matrix-results.json records exitAccepted=true,
knownExitOne=true, passed=true, normalExit=false. This is the existing Win95
exit-one boundary, not normal-exit acceptance. The independently copied
O:/tmp/d95 installation is removed. runtime34-win95-input2.* owns the process
receipt and logs; original installation hashes are retained by the runner.

run-remaining34.ps1 is now running the29 explicitly named outstanding Full
groups through OnlyGates. Process receipt/logs are boundary-audit/
runtime34-remaining.*; per-gate results will be in verification34-remaining.
No result is inferred for a gate before its actual assertion/cleanup completes.
The existing host-mirror inventory is also running read-only against its pinned
original source, with output mirror-inventory34 and process receipt
boundary-audit/runtime34-mirror-inventory.*. Neither run is yet declared passed.

## Final mirror registration and population delta

The mirror README now registers all nine changed source owners and their shared
adapter boundaries, replacing obsolete candidate-state claims. Previous README
candidate text is retained in boundary-audit/mirror-readme-before-final-registration.txt.
This is documentation-only; no original mirror code changed during this review.

mirror-inventory34 completes with zero unresolved masks: 3086 measured source
files plus2 metadata files. All1746 guest files are byte-identical to the pinned
original. The non-guest population is1340 files. To calculate the actual task
delta, mirror-before-selected.py uses the same inventory algorithm/original pin
on HEAD bytes for just the9 changed mirror sources; untouched source rows retain
the current identical-input measurements. Exact script, outputs and process
receipt are preserved, not substituted for the original tool.

| Non-guest metric | HEAD | Current | Delta |
| --- | ---: | ---: | ---: |
| Files | 1340 | 1340 | 0 |
| Byte-identical | 799 | 798 | -1 |
| Identical after supported exclusions | 1067 | 1066 | -1 |
| Differing after supported exclusions | 273 | 274 | +1 |
| Remaining diff points | 2250 | 2262 | +12 |
| Changed lines | 39347 | 39375 | +28 |

boundary-audit/mirror-population-delta34.json records the full population,
modified paths and method. Both post-exclusion file counts sum to1340. This
is a lexical census using existing exclusions, not a new semantic exclusion
approval or evidence that the whole historical mirror is reviewed. No source
baseline or population transition is introduced by this task.

## Regression directory collision and continuation

verification34-remaining passes win31-standard, guest-lfn and guest-audio.
All four Windows WAV/MIDI groups fail before guest execution because their
runner hardcodes O:/tmp/q95, which already exists (created2026-12-01, last
modified before this run). That directory is not this run's property and is
not removed or reused. Those outcomes are preparation failures, not evidence
of broken sound playback. The fail-fast runner leaves22 later groups unexecuted.

verify-guest-windows-audio.ps1 now accepts ProbeInstallRoot with the previous
default preserved. ProductVerification passes its explicit Win95ProbeRoot to
that runner. These are test-only path changes, preserving freshness/equal-length
checks, original-media hashes, assertions and cleanup. The continuation uses
the confirmed absent O:/tmp/e95 and a new verification34-remaining2 evidence
root. It retries only4 preparation failures and executes22 outstanding groups;
the3 completed groups are not rerun. boundary-audit/runtime34-remaining2.*
records the owned process. This run is not yet declared passed.

summarize-full34.py maintains full34-progress.json for all32 expected gates,
including both attempts where applicable; skipped/unexecuted gates remain
not-completed and all_passed is false until every row passes. This aggregate
is an index to actual results, not an independent acceptance assertion.
registration-doc-governance.* completes with exit0 after the mirror README
registration update.

The fresh-path continuation now records win31-wav passed in verification34-remaining2/completed-gates.json. Its earlier q95 preparation failure remains in the first run and aggregate attempt history. Other requested gates are still running; this is not Full completion.

The continuation also passes win31-midi. Both win31-wav/runtime/matrix-results.json and win31-midi/runtime/matrix-results.json explicitly record normalExit=true, knownExitOne=false and passed=true for runtime34. Thus normal Win31 shutdown is observed in these audio cases; the fullscreen/DOS-window case remains a separate failing scenario. This narrows follow-up to that scenario without claiming its cause. The configuration proposal now documents the actual helper-selected INI location and worker-start snapshot behavior.

## Win31 failure localization from existing witness evidence

The earlier statement that the failure may still be in .round_retired is too
broad. The retained runtime34 W31CHECK.EXE hashes to
CC5AC4ED30E3749DA3654259CAC42BF140AEB6DD3B21DBD76CD76DDF23323616,
matching386-dosonly0.inputs.json. ROUND.EXE is built with W31_PROMPT_CHECK and
W31_FULLSCREEN_ROUNDTRIP; the runner refuses pre-existing ready files and
clears each case's output before launch. Its saved ready record is10 bytes,
57 33 31 43 25 08 00 00 68 11, a valid W31C record.

In the authored witness, ready_name is written only after the round_retired
FindWindow loop stops finding the titled DOS window. The final ready write
precedes ExitWindows. Thus this run reached that later stage; merely adding
a new before-window-retirement marker would not resolve the uncertainty.
This proves neither that ExitWindows returned nor that every VM resource was
retired. Follow-up can focus on the exit-request boundary, preserving the
observed timeout and runtime33 exit0xFF without inferring their cause.

The same continuation passes win95-midi and wow-native-launch; all four previously blocked Windows audio groups now have passing fresh-path results, while their original preparation failures remain recorded. runtime34-inflight-package-check.json verifies all13 source-package components against the manifest during this run. Remaining groups are still executing, and the Win31 enhanced/fullscreen normal-exit failure remains open.

## Pre-mapping comparison prepared

The committed assets/release package at HEAD411150e5a has13 component hashes
matching release-manifest.json and no working-tree changes. The verification
is recorded in boundary-audit/pre-mapping-release-check.json. Unlike runtime33,
this is the preserved pre-feature release, making it a stronger comparison
candidate for the unexplained fullscreen-exit failure. stage-before-mapping.cmd
will copy those immutable images into build-owned inputs and use the existing
coherent stager; neither the release directory nor shared installations will
be written. It is prepared, not yet run, while the current regression owns the
build/runtime test window. A comparison result has not been inferred.

The same runtime34 continuation passes wow-sol-options, startup-presentation, console-font-restore, console-input-batch, ntvdm-export-ordinals, wow-frontiers and Console-17. full34-progress.json now indexes17 passes, the retained enhanced Win31 failure and14 incomplete groups. No extra product change or repeat of prior passes was made; git diff --check passes.

## Runtime34 regression accumulation:31 of32 gates

verification34-remaining2 completes with exit0 and all26 requested groups
executed. Its explicit success message is targeted-only, not complete Full.
Together with the3 earlier passes, guest-media and the separately accepted
Win95 startup boundary, full34-progress.json now records31 passes and exactly
one failure: win31-enhanced fullscreen/normal-exit. The initial4 directory
preparation failures and successful retries remain in each row's attempts.
The verifier confirms identical13-component package hashes at completion.
No shared-publication acceptance or S closure is claimed.

stage-before-mapping.cmd completes with exit0. All13 staged InputSha256 values
match the corresponding committed release-manifest Sha256; only the staging
identity is renewed by the established tool. pre-mapping-win31.* now records
an active same-scenario comparison from runtime-before-mapping and a fresh
O:/tmp/p00w31c guest copy. The comparison has not yet produced a verdict.

## Completed pre-feature comparison and closure disposition

The pre-mapping comparison is terminal, superseding the pending statement
above. verification-before-mapping-win31/runtime/matrix-results.json records
probeStarted=true, progmanAndMode=true, normalExit=false, passed=false. Its
observer records exit0xFF after the fullscreen roundtrip handshakes. The
owned O:/tmp/p00w31c copy was removed. runtime33 gives the same exit0xFF
class; runtime34 instead times out. These results establish a normal-exit
failure without the mapping feature, but do not prove identical causes or
convert the runtime34 gate into a pass.

The full34-progress.json aggregate remains31 passed,1 failed. The unchanged
sb_pcm.c include-root failure also remains a failed full-library check;
affected-object checks are narrower passing evidence. Neither gate is waived.
No shared publication, commit, push or S closure has occurred. Remaining
preparation includes final owned-text formatting and source/package identity
reconciliation; original mirror bytes must not be normalized.

## Final owned-text and package-source reconciliation

Owned text normalization completed for45 files; each pre-edit byte copy and
SHA256 pair is retained in boundary-audit/owned-lf-final/receipt.json.
Only CRLF became LF; original mirror sources were excluded. The50-entry
runtime34 source inventory reconciles to32 byte-identical files,17 exact
CRLF-to-LF-only changes and1 mirror-registration README update. No unexplained
production-source difference remains in that inventory. This preserves the
behavioral scope of runtime34 results, without claiming its raw source hashes
match the normalized working tree. git diff --check passes.

## Final boundary review: path forms and context selection

Re-read production guest_drives.c, guest_nt_path.c, guest_fs_instances.c,
worker initialization and selected mirror binding headers. Configured roots
are selected in resolve_depth after guest-relative paths are made absolute;
NT conversion consumes that resolved host path and clears the historical
relative-directory record through the existing adapter. No host current-
directory handle is used to resolve a mapped relative path. OEM/LFN and
COMMAND binding headers enter the same provider; handle-only reads/writes
retain the opened handle and do not perform a second path translation.

The NIDDB selector rejects a non-CPU thread before touching instance state.
VM creation clones mutable cwd/SUBST state and shares the immutable root map;
retirement closes the selected clone. Native launch captures image/cwd before
asynchronous execution. These are source ownership findings, supported by
the separately indexed runtime32 VM/worker and runtime34 DOS launch cases;
they are not fresh runtime runs or blanket Windows lifecycle acceptance.

An explicit limit is now surfaced in the configuration proposal: with mapping
active, guest UNC and explicit device namespace inputs are rejected with
ERROR_NOT_SUPPORTED. guest-paths.c includes the extended C-path rejection
and failed rename destination control. A directory-backed mapping does not
provide raw-sector disk semantics. Native host program arguments and namespace
remain host-owned; this task does not promise arbitrary argument rewriting.

Closure-doc-governance completes with exit0 for the preceding normalization
and status update. This subsequent boundary documentation requires its own
final governance result before delivery. The two failed gates remain open.

## Owner rejects exceptions: root-cause investigation reopened

Owner explicitly rejects waiving the failed gates. The library checker failure
is reproducible from production composition: softpc-pcm.cmake compiles
compat/sb_pcm.c with the original profile; targets.cmake prepends lib-softpc.
The source consumes NT/SoftPC CPU declarations and directly calls
cpu_interrupt(CPU_SIGIO_EVENT,0), plus DspServiceTransfer. The sound derivation
record explicitly identifies these executor adaptations. This is a real
ownership/dependency mismatch, not merely a missing checker allowance.
A correction must preserve the PCM import identities and executor event
semantics while restoring dependency direction; no whitelist was added.

exit-diagnosis34 repeats the runtime34 fullscreen case with read-only CPU
sampling and a fresh owned Win31 copy. The compiled ntvdm input hash matches
runtime34; the exact link map is retained. The runner exits1 (failed gate),
while the launcher exits0xFF in14812ms, rather than timing out. Thus runtime34
can reproduce the same exit class as the pre-feature package. Four snapshots
were attempted; the last returns69 as process reads become unavailable, so
its partial output is not a complete atomic snapshot. Its retained first
sample shows real mode, devices inactive and PCM stream zero. The instruction
bytes include BOP54:01 followed by COMMAND's conditional branch, matching the
original command retrieval path. This does not establish a normal exit.

Original tcode.asm supplies SCS_EXIT_CODE from RetCode (AH cleared), after
command1.asm obtains INT21/AH4D status. cmdmisc.c reads CMDINFO.ReturnCode into
VDMInfo.ErrorCode. A second diagnostic adds raw real-mode DS:DX bytes and the
VdmExitCode symbol to the read-only sampler, without product changes, to
check where0xFF first becomes observable. Its evidence root is
exit-diagnosis34-return. Do not infer the result before that run finishes.

The second run is terminal: runner exit1, launcher exit0xFF,13 sampler
invocations. No product bytes changed. It did not capture a decisive
real-mode CMDINFO.ReturnCode at the terminal transition, so the guest-return
hypothesis remains unproven. Source review finds VdmExitCode initialized to
0xFF in nt_reset.c and passed unchanged to ExitProcess by host_terminate;
cmdmisc.c writes it only on its selected command-completion path. Observing
255 in the sampler is therefore not proof that Windows returned255. The next
necessary observation is the termination call source and whether normal
command completion updates the code. Do not change the default to0 or treat
these two exit0xFF repeats as passes. Original150s timeout remains distinct.

## Exit caller diagnostic package

Added a separate exit-trace target using the existing diagnostic projection
pattern. Only project-owned mvdm_softpc_worker_exit.c is projected, with an
exact reversible insertion at authorize_exit entry; no original mirror source
is transformed. The test-only header captures native caller addresses and
VdmExitCode before the original permission wait, preserves LastError and
leaves the original function body intact. Output is enabled only by the
explicit NTVDM_TEST_EXIT_TRACE environment path. It is not in the ordinary
image and cannot substitute for ordinary-package acceptance.

build-exit-trace completes with exit0 including the VdmTib overlap check.
stage-exit-trace completes with coherent-package verification. The isolated
runtime34-exit-trace run is owned by exit-trace34/process.json with its exact
link-map hash. Its result remains pending; no claim is inferred from startup.

## Exit caller resolved in the second diagnostic

runtime34-exit-trace2 staging and the exit-trace34-second run complete. The
launcher still exits0xFF; the gate fails. The recorded direct callers map to
mvdm_softpc_terminate+5 and host_applClose+5. The raw stack's immediately
following return address maps to cmdGetNextCmd+0x311. Raw stack values are not
generally a reliable unwind; this candidate was separately checked against
the exact staged PE disassembly. At preferred address0055FA5F it loads
VDMInfo.ErrorCode, at0055FA67 it stores VdmExitCode, and at0055FA6C it calls
TerminateVDM, returning to0055FA71 (the recorded address). This is the
DosSessionId/CloseOnExit normal command-completion branch at cmdmisc.c151-152.

For this execution, the earlier untouched-default hypothesis is contradicted:
255 was assigned from VDMInfo.ErrorCode before termination. The remaining
question is upstream guest status, not an unobserved host default. Both
entry records occur on the same CPU thread during terminate and host_applClose;
they do not establish duplicate independent termination attempts. No return
code was changed, and no gate is promoted to pass. Next inspect which guest
image/command supplied this completion and why its DOS status is255. The
original timeout is still not explained by these completed exit runs.

## Third diagnostic: timeout before host termination

exit-trace34-third completes with runner exit1 and observer150s timeout.
Its ordinary handshakes and W31READY record were generated, but no exit-stack
file was written. CPU samples continue in protected guest code. This is not
the previously observed cmdGetNextCmd255 completion; absence of an entry log
alone cannot prove what ExitWindows did. The same diagnostic hook worked in
the preceding packages; the added raw CMDINFO capture had no opportunity to
run because the entry was not reached.122 sampler invocations are retained.

Added optional ROUNDTRACE.EXE using W31_EXIT_RETURN_TRACE, separate from the
unchanged ROUND.EXE acceptance witness. It records the AX result to EXITRET.BIN
only if ExitWindows returns; the runner preserves that optional record before
owned-copy cleanup. Missing records remain ambiguous between a nonreturning
call and a failed record write. The normal exit/handshake assertions remain
unchanged. run-exit-return.ps1 starts the fresh exit-trace34-win16return case;
its result is pending. No product fix or acceptance waiver is claimed.

## Win16 return witness: first run inconclusive

exit-trace34-win16return completes with150s timeout,121 sampler invocations,
no EXITRET.BIN and no host exit-stack log. All roundtrip handshake fields and
the existing ready record are present. This is not proof that ExitWindows
returned FALSE; the missing output cannot distinguish an unreturned call from
a record failure. Local original USER definitions identify ExitWindows at7
with DWORD/UINT parameters, matching the authored witness (all-zero arguments).
Microsoft KB Q75629, retained at
https://jeffpar.github.io/kbarchive/kb/075/Q75629/ , confirms the session-end
query/cleanup protocol; it does not establish this run's failure cause.

An attempted standalone surface capture returned65 opening the private desktop;
no bitmap was produced and no input was sent. The next diagnostic routes the
existing SurfaceObserver through the runner's own context. ROUNDTRACE now
writesFFFF to EXITRET.BIN immediately before ExitWindows and overwrites it
only on return. Its ordinary ROUND counterpart remains unchanged. The fresh
exit-trace34-win16surface run is active; no verdict yet. No product return-code
change or failure waiver is introduced.

## Exit call entered; VMM interrupt-frame path identified

exit-trace34-win16surface ends with150s timeout. EXITRET.BIN isFFFF, proving
the diagnostic writer ran immediately before ExitWindows; it was not replaced
by a returned AX value. The host exit hook remains unreached. Existing surface
capture through the runner works: samples include startup, Program Manager,
and later black frames; no dialog was identified in the inspected frames.
These are diagnostic observations, not acceptance or proof of a universal
absence of dialogs.127 CPU sampler invocations are retained.

Read-only WIN386 extraction uses original supplied image SHA256
6006860ae1003114583d70a1c6447247e1280a99633202912092a5f06a0c22a5.
The initial VMM module selection fails before output because the W3 entry is
named WIN386; corrected explicit WIN386 selection succeeds. The exact sampled
instruction sequence at linear8000A16B matches object1 offset916B, consistent
with loaded object base80001000. That code reads a real-mode interrupt vector,
reduces saved SP by6, exchanges saved IP/CS and writes FLAGS onto the client
stack. Samples at8000A404 match the caller which loads the current VM client
frame from [EBX+8]. This identifies an interrupt-frame simulation path, not a
specific corrupt value or root cause. Next observe the saved client frame and
interrupt target. No guest binary or memory is modified.

## Client-frame diagnostic completed via the255 branch

exit-trace34-clientframe completes with runner exit1 and launcher255, rather
than the timeout targeted for frame sampling. The entry log now directly reads
the real-mode CMDINFO at9F477: ReturnCode255, TSR0, batch0. ExecPath is empty
at this next-command boundary, so this field does not identify the completed
image. EXITRET.BIN remainsFFFF; no returned ExitWindows result is recorded.
Only10 sampler invocations were possible and no VMM client candidate was
captured. This strengthens guest-status provenance but does not identify the
upstream producer of255. A fresh targeted repeat, clientframe2, is prepared
to observe the unresolved intermittent timeout; ordinary passing gates are
not rerun and no product bytes are changed.

The clientframe2 targeted repeat also exits255 (runner1), with10 sampler
invocations and no target VMM frame capture. Its entry log again reads
CMDINFO.ReturnCode255 directly. Repeating that configuration did not resolve
the timeout path, so the next experiment is a controlled input difference:
NoExitSound clears only Sounds/SystemExit in a fresh owned Win31 WIN.INI,
preserving original before/after bytes in its evidence directory. Original
O:/w31 remains untouched. The ordinary driver, package, fullscreen workflow
and all assertions remain unchanged; a pass would be a diagnostic correlation,
not permission to disable sounds in the product or clear the failing gate.
exit-trace34-noexitsound is running; no verdict has been inferred.

## Windowed-retirement diagnostic control

exit-trace34-retirewindow retains both original fullscreen transitions and all
input handshakes, then uses an optional observer-only setting to switch back
to graphics before delivering the final K. Its report explicitly adds
diagnostic-retire-windowed=1. This is a different diagnostic input and cannot
clear the ordinary fullscreen gate. The native observer was actually rebuilt
by observation-tools (retire-observer-build3.exit=0); the earlier rejected
target and win31-matrix-only build are retained and were not treated as builds
of the modified observer.

The control completed with runner1,11 snapshots and guest ReturnCode255 at
the host exit hook. It did not time out in this run, but original-input runs
also sometimes return255, so no claim that the switch removes the timeout is
supported. Fullscreen retirement is not necessary for the failure. The
earlier doc-governance attempt reached its60s deadline and was terminated;
it supplies no new governance pass.

Next instrumentation uses the original VDDInstallUserHook process create and
terminate notifications, installed from a separate generated copy of owned
mvdm_dpmi_binding.c. The original mirror and ordinary product units remain
unchanged. The test-only callback records PDB identity, CPU-thread registers,
DOS service code bytes and a bounded stack read using original SAS on that
CPU thread. It is intended to locate the upstream termination status and
completed image, rather than repeatedly observing COMMAND's final result.
The separate diagnostic build is in progress; no runtime conclusion yet.

## Exit-sound negative control and client target sampling

exit-trace34-noexitsound completed with runner1 and observer timeout150s;
normalExit=false. Clearing only WIN.INI Sounds/SystemExit did not remove the
failure. This does not exclude all sound-driver effects, but supplies no basis
for disabling exit sound as a correction. Original installation bytes were
unchanged. The ordinary acceptance gate remains failed.

Six candidate VM86 client frames were captured in samples92-99, including
saved CS:IP FF70:0101 and FF70:018B, SS A710 and SP835E/8364. These are
non-atomic reads during VMM interrupt-frame manipulation: neither a corrupt
vector nor a coherent fault state is established. The snapshot tool now also
reads the candidate VM86 target, stack and first eight vectors through the
same guest page tables, without writes or CPU suspension. Its native build
passed (boundary-audit/snapshot-target-build.exit=0).

The audio and fullscreen fixtures share the same final all-zero ExitWindows
call in win31_startup_contract.asm; the failing branch first retires a DOS
window, whereas the passing audio branch performs MCI playback/close. This
rules out a different ExitWindows argument sequence as their static difference;
it does not isolate DOS-window teardown from fullscreen transitions or timing.
exit-trace34-clienttarget restores the original exit-sound setting and collects
the additional target bytes; its result is pending. No product fix or waived
gate is claimed.

## Client-target follow-up: discard bytewise frame interpretations

exit-trace34-clienttarget completed with runner1 and timeout150s, with the
original SystemExit setting restored. The owned copy was removed by its
normal cleanup. No host exit-hook record was produced.

Review found that the original page walker used one ReadProcessMemory per
byte. This can mix successive VMM frame states. Consequently the earlier
FF70/FFFF/00FF segment values and truncated offsets are not evidence of guest
memory corruption. The sampler now reads each contiguous page chunk in one
operation; this reduces tearing but does not make the overall CPU snapshot
atomic. A separately named ccpu-snapshot-block.exe was built successfully and
used for12 bounded samples on the same live owned worker31244 before timeout.
Their block-N.json records retain process and binary identity; the ongoing
original sampler and its evidence were not replaced.

The block samples repeatedly identify candidate CS:IP0070:018B. Target bytes
1E 50 B8 40 00 8E D8 F7 06 14 03 00 24 match the original FIRET macro in
src/mvdm-host/inc/vint.h, used by the DOS BIOS intret entry in msbio1.asm.
The macro examines NTVDM state and saved TF/IF, choosing IRET or the emulated
return path. This is a specific interrupt-return location, not evidence that
the macro itself is defective. The candidate SS:SP A710:835E points into the
video aperture; raw SAS-backing bytes there cannot alone establish the stack
contents as seen by emulated CPU/video access. Do not claim stack corruption
from the zero raw read. The next causal question is how shutdown reaches this
client return state and whether its CPU-visible saved frame is valid.

## Upstream255 producer: original WIN386 DOS exit

The original VDD process hooks work in diagnostic runtime34-exit-trace4.
exit-trace34-pdb records DOS and VM86 process creations and terminations on
the CPU thread, including kernel, WIN386 and WIN teardown, then host255.
runtime34-exit-trace5 adds the original PDB+2e saved user-frame read, whose
layout is documented by local original pdb.inc and dossym.inc. The resulting
exit-trace34-pdbframe run again completes with255, not timeout. Both builds
and coherent stages passed; neither is an ordinary-product acceptance run.

In pdbframe, the fullscreen child and its COMMAND terminate with saved AX4c00.
The kernel termination also records4c00. Original WIN386 PDB1267 then records
AX4cff and saved return IP0655; WIN PDB120f records4cff and return IP029b.
The DOS exit routine overwrites saved user_CS with CurrentPDB, so that field
alone is not the original caller's CS. PDB identity/MCB names, MZ loading
layout and exact original instruction bytes are used together here.

Read-only original WIN386.EXE DOS-stub disassembly (MZ header size0200,
initial CS0) locates MOV AH,4c / INT21 at0651/0653, followed by0655.
The prior path either emits an error buffer beginning CS:001d and forces
ALff, or reads its return status from CS:001c. Thus the first sampled255 is
already supplied by WIN386; the evidence does not yet distinguish these two
upstream branches. Original WIN.COM (SHA256
0e34b06601b2c9056186c937e2baa8adf14bd572fd15bc72b8b7fff679aa2e47,
44170 bytes) reads child status via AH4d and preserves AL through its AH4c
exit at0297. Its matching runtime frame supports actual forwarding, rather
than attributing the255 to COMMAND or the host default.

Text-only disassembly evidence is retained in boundary-audit/
wincom-exit-disassembly.txt and win386-dos-exit-disassembly.txt. The next
diagnostic package6 reads the identified WIN386 status/error buffer at its
real-mode termination notification. Its build and coherent stage pass;
exit-trace34-pdbmessage is in progress. No guest bytes are patched and no
error value is changed. The separate intermittent timeout is still unresolved.

## WIN386 error-buffer branch confirmed

exit-trace34-pdbmessage completes with runner1,10 sampler invocations and
host255. Its synchronous termination notification for original WIN386 reads
CS:001a flags0002, CS:001c statusff, and CS:001d bytes0d0a00 (CR LF NUL).
The original disk image initializes statusff and the message buffer empty.
The buffer is therefore nonempty at exit even though it contains no human
error explanation. The original DOS-stub test at05b7 necessarily chooses
the nonempty-message path; that path sets ALff at05fa before AH4c/INT21.
The captured user-frame AX4cff and saved return IP0655 agree with this path.
This establishes the immediate255 producer without modifying the return code.

It does not yet identify the writer of the CR/LF message or why the normal
shutdown status was not supplied. The next investigation should compare this
buffer and teardown notifications against an actually passing Win31 scenario,
then trace the shutdown/error-message writer. Neither the empty-looking text
nor the same failure in a pre-mapping package permits a failure waiver. No
production source changes, normal-exit acceptance or shared publication are
claimed. All owned diagnostic runners in this sequence are now terminal.

## Same-package passing control and default VMM error text

exit-trace34-audiocontrol runs the existing Win31 WAV test using the same
runtime34-exit-trace6 and original installation source. It passes8 MCI
operations, two reopen rounds, rendered endpoint witness, and normalExit=true;
runner0 and11 snapshots. Its WIN386 buffer has status00 and an empty message,
with flags0002 as in the failed case. This shows the instrumentation does not
inevitably cause255; it is not acceptance of the failing fullscreen workflow.

Read-only inspection of the already identified original VMM object locates
the exact CR/LF/NUL default string at object1 offset127ec. At9895 the error
path preserves the first error pointer; when ESI is null it selects127ec.
The routine at997a copies that string to the DOS-stub buffer at base+1d;
99c1 separately sets the saved status at base+1c. This identifies a specific
default-error path, but no runtime caller of it has yet been captured.

An owned native x86 debugger fixture observes one byte write in the current
test worker. It uses the VDD creation record to identify WIN386 PDB/CPU thread,
the exact worker map/snapshot for SAS backing, and watches load-base+1d.
Zero writes are ignored. A nonzero write pauses the diagnostic process while
the read-only snapshot captures full-width paged guest SS:ESP, then clears
the watch register and detaches. Its45s deadline also clears the watch before
detach. This intentionally perturbs timing and cannot serve as ordinary
runtime acceptance. Both tools compiled; exit-trace34-writewatch is running.
No imported guest image or ordinary product source was modified.

## Native-debugger interference investigation

writewatch attached and armed its byte watch but the target exitedc0000005
before any write hit. No guest writer was captured. The first cleanup refused
to remove the owned copy while it was in use; a retry named watchevents stopped
at preparation because that copy still existed and executed no guest. After
the runner terminated, a read-only process inventory found no remaining user
of the exact stage/copy and the standard owned-copy cleanup succeeded.

watchevents2 adds exception logging rather than repeating an unobservable
failure. It records the attach breakpoint, then a first- and second-chance
access violation at host71411369 reading2c on thread34828. The observed CPU
thread was11572, so this is not the watched CPU write. It again supplies no
ordinary product regression evidence. The target exited; watch state was
retired with that process. Its final cleanup was retried successfully after
the runner terminated, with the same ownership checks.

Original dbgdll.c explicitly queries ProcessDebugPort on DLL_THREAD_ATTACH
and calls DbgAttach when an external debugger appears. This is a concrete
possible interference path, not yet proof that71411369 belongs to that DLL.
The Microsoft [debug exception protocol](https://learn.microsoft.com/en-us/windows/win32/debug/debugger-exception-handling)
was checked: unknown first-chance exceptions must be passed to the target's
handlers, as the fixture does; unhandled second-chance exceptions terminate
the target. No exception was hidden to make the test pass.

Diagnostic package7 logs NTVDMD.DLL's actual module address and optionally
calls DisableThreadLibraryCalls before attaching the external observer.
Only the diagnostic environment selects this intervention; ordinary product
and original DLL bytes remain unchanged. The watcher is permitted to attach
only after the callback records quiet=1. This is an instrumentation control,
not a proposed product fix. Build/stage pass; watchquiet is in progress.

## Owner-requested base advance to fd6871d65

The independent branch was fast-forwarded from 411150e5a to
fd6871d658236c46fce136fe4b05bfe2892a81d9. All 153 pre-update local files
were backed up before stashing; 138 remain byte-identical and 15 integrate
upstream changes. Eleven stash-apply conflicts were resolved, preserving
the T486 packet, both rule additions, upstream fixture fixes and local mapping
controls. Index is empty; work remains uncommitted. The exact backup, retained
stash identity, preservation check and receipt are in
`build/private-drives/base-advance-fd6871d65/`. Git diff checks, JSON parsing
and parsing of nine changed PowerShell scripts pass. No merged-base runtime
acceptance is claimed; all earlier runtime34 evidence remains old-base evidence.

## New-base Win31 failure evidence and rebuild

The new base includes S24 P42 (`docs/etc/evidence/t485-s24/p42.md`):
its independent investigation traced the same Win31 exit255 symptom to
KRNLEXEC retaining an extra DOS EXEC return frame across Win386 teardown.
The upstream fix tail-chains the original interrupt frame and records real
roundtrip/normal-exit acceptance. This is upstream evidence, not yet local
mapping-package acceptance. The unchanged local baseline passes the current
`verify-guest-media.py` check (71 archive/declared identities).

The new-base cached build is owned by PID34364, started 2026-12-02 20:03:33
local time, with logs in `build/private-drives/base-advance-fd6871d65/`.
A restricted-context process query incorrectly hid that process; a duplicate
foreground attempt failed Ninja recompaction with Permission denied. Do not
interpret its shared build-exit.txt value1 as PID34364 completion while that
process is live. Subsequent checks use same-permission CIM identity queries.
No new runtime or successful new-base build is yet claimed.

New-base build PID34364 completed with exit0; isolated runtime35 staging
and observation-tools build completed with exit0. Package
755C1C20-B790-4E7C-B00E-8B261AB47217 passes13 host hash checks and71
archive/declared identities. The Win31 enhanced roundtrip runner is PID36056
(receipt and logs in the base-advance directory). The rebuilt library boundary
check still fails at compat/sb_pcm.c including lib-softpc; no waiver or
architecture correction has been applied.

Runtime35 Win31 enhanced roundtrip completes: matrix normalExit=true,
knownExitOne=false, passed=true; observer exit=0x00000000. All five roundtrip
markers pass, and owned O:/tmp/q11 installation copy is absent after cleanup.
Evidence: `build/private-drives/base35-win31-roundtrip/`. This is the ordinary
no-mapping product regression, without exit tracing or sound suppression;
it resolves that local old-base failed gate for runtime35, not all mapping
acceptance. DOS mapped/no-map/invalid-target controls now run sequentially.

Runtime35 DOS mapped/no-map/invalid-target controls all pass with worker
exit observed and owned stages removed. Case receipts are indexed by
`build/private-drives/base-advance-fd6871d65/dos-controls.json`. Mapped case
produces the expected guest file; no-map and invalid-target controls do not.
No runtime-file mirroring or package-temp compensation was enabled.

Runtime35 interface continuation passes LFN path, LFN file operations, added
drive/DPB queries, private SUBST and Win31 enhanced mapped-file read/write.
The Win31 mapped witness contains exact WIN31-MAP-OK CRLF, matrix normalExit
and passed are true. Five receipts are indexed by
`build/private-drives/base-advance-fd6871d65/interface-controls.json`.
The two-VM A-first/B-first controls are now running; not yet claimed passed.

Runtime35 two-DOS-VM mapped context tests pass in both completion orders
(A then B, B then A), with ExecParent and InstanceDriver enabled. Each
receipt records pairDone=true and matrix normalExit=true/passed=true.
Existing witness assertions check independent cwd/private SUBST and parent
EXEC returns; these are filesystem-context tests, not a new claim that all
native I/O/lifecycle scenarios passed. Indexed by
`build/private-drives/base-advance-fd6871d65/vm-pair-controls.json`.

Runtime35 independent worker overlap, managed cancellation and forced worker
termination all pass. Distinct package/worker identities overlap; A exits
while B remains alive without a result, then B completes. Both termination
controls prove worker exit before scope cleanup, guestCompleted=false and
hostZAbsent=true; owned stages are absent. Receipts are indexed by
`build/private-drives/base-advance-fd6871d65/lifecycle-controls.json`.
Runtime35 mapped native image/cwd also passes (native-control.json); Win95
mapped-file validation is still running.

Runtime35 Win95 mapped-file validation passes with exact WIN31-MAP-OK
CRLF. Result explicitly records knownExitOne=true and normalExit=false;
this uses the existing accepted Win95 exit1 boundary, not normal exit0.
Evidence: `build/private-drives/win95-02ee729013824548b06663ca5e322e2b`,
indexed by base-advance-fd6871d65/win95-control.json.

Runtime35 continuation diagnostic target and authored nested/ordered probes
rebuilt successfully; runtime35-diag staging succeeds with13 manifest hash
checks. This is a separate diagnostic package, not a modified ordinary
runtime35. The mapped/unmapped direct inner-DOS controls are now running;
base-advance nested-controls-process.json identifies PID10280 and its scope.

Runtime35-diag nested controls both pass. Mapped inner DOS programs write
NESTED-MAP-A/B and return37/38 through the host shell and outer VM. The same
probe with an empty Drives section returns51 in both roles without success
files. Both cases record three continuations per VM, zero continuation and
callback errors,320 callback checks, normal Windows exit and unchanged
original installation bytes. Both owned installation copies are removed.
Receipts: base-advance-fd6871d65/nested-controls.json and each runtime
vm-pair.json. Scope remains direct inner DOS mapping with diagnostic 54:0A
input stimulus, not general interactive I/O or the old extra COMMAND /c
return-code discrepancy.

Current-source guest-paths.exe rebuilt and passes against a fresh absolute
build-owned root. The first invocation omitted the required pre-created root
and failed CreateDirectory at line526 with ERROR_PATH_NOT_FOUND before
resolver initialization; retain guest-paths.log/guest-paths-exit.txt. Correct
setup, same binary and unchanged assertions pass in guest-paths-prepared.log
(exit0), including configuration failures, instance isolation, mapped volume
and short-name identities, private SUBST and missing-target no-fallback.
This native test supplements, not replaces, the runtime35 guest witnesses.
Full PID28632 currently records guest-media, Win30 enhanced and Win31 standard
passed; Full remains running with no final result.

Current generated build graphs pass the scoped mapping-library boundary
check: requested guest_drives/files/oem/fs/nt_path/device_map and application
objects plus their generated prerequisites yield75 worker A/B objects and1
launcher A/B object checked. Receipt: base-advance-fd6871d65/
mapping-library-boundary.log (exit0). This is explicitly narrower than the
full-library check, which still fails at sb_pcm. Full integration and document
governance are running; no final gate success is inferred.

The document governance process completes with exit0 and reports passed
(base-advance document-governance.log). Full now records4 passed gates:
guest-media, Win30 enhanced, Win31 standard and Win31 enhanced. The original
Full PID28632 remains live; later gates and final cleanup are pending.

A concrete sb_pcm boundary correction is prepared, not applied, under
base-advance-fd6871d65/sb-boundary-candidate/candidate.patch. It moves the
existing DSP-service wrapper and CPU SIGIO notification into nt_sbdsp.c,
passes the existing lib_audio_pcm_notify callback into shared PCM open,
narrows B compile flags, and includes the pinned lib-softpc import in A/B
checking rather than adding an exemption. Six files; protected nt_sbdsp.c
has3 logical points,+14/-1 (15 changed lines), exceeding the owner standing
9-line approval. Owner approval has been requested with exact scope and
example. git apply --check passes; no candidate compile/runtime claim is
made and the production tree is untouched. Full PID28632 continues.

Runtime35 first Full terminates after7 passes and4 Windows audio preparation
failures: the caller supplied existing O:/tmp/q95, overriding the merged
audio runner fresh-directory default. No audio playback was reached in those
four failures. The test-only caller now supplies a root only for an explicit
Win95 override; otherwise the existing fresh-root helper chooses the copy.
No product or audio assertion changed; q95 was not removed. Syntax and diff
checks pass. Remaining continuation requests4 failed plus22 unexecuted gates,
retaining7 prior passes. Process receipt: remaining-process.json. Windows
reused PID28632; distinguish the new start time from the completed first run.
Consolidated documentation governance separately passed exit0.

Runtime35 continuation win31-wav passes after the test-caller correction.
The owned copy is q0j rather than the pre-existing q95; preparation and
actual WAV assertions complete. Remaining gates continue under the
20:56:30 PID28632 instance. Current mirror inventory is also running in
execution session16689, with log/exit receipts in base-advance-fd6871d65;
no complete census or final Full result is yet claimed.

Runtime35 mirror inventory completes exit0, unresolved exclusions0. Guest
1746/1746 files remain byte-identical. Host census1386points/6474lines and
non-mvdm713points/28790lines describe the entire current baseline, not this
feature delta. Host increase over runtime34 (+5points/+21lines) is exactly
dpmi32.h/int31.c/stack.c; all three byte-match new HEAD and have no local
change. Reconciliation receipt: base-advance mirror-host-reconciliation.json.
This is a lexical census, not blanket semantic approval. Win31 MIDI now
also passes in the remaining Full continuation; later gates are still running.

## Runtime35 completed Full reconciliation

The continuation process (PID28632, start20:56:30) is now absent and its final
log reports successful selected gates. All26 requested gates pass, including
four actual Windows WAV/MIDI retries, nested-window handoff and DOS4GW/Nesticle.
Combined with the first run's7 distinct passes, runtime35 has33/33 Full gates.
Both runtime manifests match exactly; all13 package component hashes and all50
recorded mapping source hashes were checked again after completion. Receipt:
build/private-drives/base-advance-fd6871d65/full-reconciliation.json. Both attempt
records remain embedded, including the four original audio preparation failures.
The test-caller repair changed preparation only; no product change or assertion
relaxation occurred. Documentation governance passed immediately before this
result update and must be checked again for the final document state.

This is acceptance evidence for the isolated runtime35 package, not shared
publication or task closure. The full-library sb_pcm boundary failure remains;
its six-file candidate is unapplied pending the already-requested protected
source approval. No candidate build or runtime verification is inferred from
runtime35's passing regression.

## Base advance to the committed PCM ownership repair

Owner requests resuming drive mapping on the repair commit. HEAD fast-forwards
from fd6871d65 to67ff9c46f;153 original local files are preserved in the backup
under build/private-drives/base-advance-67ff9c46f. The stash remains retained.
Only three documentation merges and the environment manifest differ from the
snapshot;149 files are byte-identical, no local source is missing. Both indexes
and the independent T486 packet are retained. The PCM source is byte-identical
to the repair commit, with no further local PCM changes. Runtime35 Full33/33
remains prior-base evidence. Runtime36 build and merged-tree validation are
pending; no new Full or task closure is claimed.

## WOW32 inherited include-path correction

On the new base, cached build succeeds but the full A/B checker reproduces the
main-tree WOW32 failure: a B unit inherits directory-level binary/C1 include
roots from tools/build/wow32/CMakeLists.txt. Its own compile flags already name
the needed inward roots. Clearing the target INCLUDE_DIRECTORIES property for
B units rebuilds successfully; the checker then exposes the same inherited
roots on lib-win32/crt-compat. The correction therefore applies to all declared
A/B source roots (compat, lib-nxvm, lib-win32, lib-softpc), using three lines in
the shared wow_unit owner. C target paths and explicit unit flags are unchanged.
No mirrored source or checker allowlist is changed. Both failed checker attempts
are retained in base-advance-67ff9c46f/library-before.log and library-after.log.
The complete A/B correction build is pending; no full-gate pass is inferred.

The complete A/B include-inheritance correction builds with exit0. The unchanged
expanded library checker passes all8 graphs:125/78/34/28/26/2/33/13 objects.
Its previous failure records remain. Runtime36 stages successfully with UUID
EA526CBE-71AC-49A1-B8BF-7534C6FD66F4;13 hashes match its manifest. The combined
mapping and Full runner now executes against that package, with owned process
identity and deadline in validation-process.json. Full and lifecycle results
are not inferred from the successful compile or static boundary check.

## Runtime36 mapping source and regression reconciliation

The runtime35 and runtime36 mapping inventories contain the same50 paths.
49 are byte-identical; only src/mvdm-host/README.md differs. The comparison is
saved in build/private-drives/base-advance-67ff9c46f/mapping-source-comparison.json.
This is a mapping-inventory comparison, not a complete worker or Windows
source-equivalence claim. The base advance also changes PCM ownership,
Windows client code, addon inputs and build composition; runtime36 therefore
has its own mapping controls and Full regression.

Runtime36 mapping-reconciliation.json records passing mapped/no-map/invalid
DOS, LFN path/file, added-drive, private SUBST, Win31 mapped files and both
VM completion orders, separate workers, cancellation/force kill, native launch
and Win95 mapped-file controls. The Win95 result retains knownExitOne=true
and normalExit=false. It is not normal-exit acceptance.

The identity-checked validation runner remains live. At this observation,
completed-gates.json contains five passing Full gates (guest media, Win30,
Win31 standard/enhanced and Win95). Full and delivery remain incomplete.
Runtime-owning-drive, diagnostic nested and VM reuse/retirement results retain
their original package labels; the unchanged mapping inventory does not turn
those historical executions into runtime36 executions.
## Runtime36 completed Full and independent release synchronization

Full completes33/33 distinct gates with no failed gate, runner exit0 and
observed termination of PID33296. All13 component hashes match the tested
manifest; the inventoried production sources are unchanged (README-only
change recorded). The [structured delivery receipt](runtime36-delivery-result.json)
combines actual gate results, mapping controls, source limits and mirror census.

The worktree assets/release now contains the same13 components and manifest
as build/private-drives/runtime36/system32. Its prior set was backed up and
hash-verified before replacement. No shared installation or main checkout was
changed. The isolated runtime preceded Full; release assets were synchronized
after Full. This is not a claim of the prescribed pre-Full dual-publication
order. No repeated Full is inferred necessary for byte-identical copied files.
Commit, push and final closure remain pending.

The full non-guest mirror population is1355:815 byte-identical,1113 identical
after supported exclusions,242 different,2030 points and35031 changed lines.
Against67ff9c46f the delta is0 files,-1 byte-identical,-1 exclusion-identical,
+1 different,+12 points,+28 lines. All measured source hashes were rechecked;
1746 guest files remain byte-identical and unresolved masks are zero. This is
a lexical census; it does not substitute for the registered boundary reviews.

## S2 owner-requested code-quality cleanup

Input is squashed commit9ca44de80 (tree-identical to the former two-commit
S1 delivery). The owner requests a complete disposition of redundancy,
overlap, nesting and special cases, followed by actual cleanup. No imported
source or original guest media is changed by the current cleanup.

| Finding | Disposition and reason |
| --- | --- |
| No-map startup allocated all drive state and imposed a drive-letter host CWD | Changed: absent/empty mapping returns success with NULL context before querying host CWD; worker skips NIDDB filesystem registration. Invalid configuration still fails. |
|26 maximum-capacity cwd allocations, about1.625MiB before contents | Changed: actual-length owned strings, one reusable initialization scratch buffer. Clones reuse the same string-copy helper. Root reset remains safe because stored absolute paths have at least four WCHARs including NUL. |
| Clone loop repeated allocations and nested SUBST copying | Changed: shared copy helper and early continue for absent aliases. Shared immutable map references and lock remain. |
| Direct fixture CreateFile and production open had separate execution implementations | Changed: one explicit-context open core receives the provider and OEM retry flag. Production chooses context once; direct fixtures call the same core. Device and console semantics retained. |
| OEM bind was a pure alias for general filesystem binding | Removed alias; worker/tests call filesystem bind directly. |
| OEM open had a pure wrapper around a private function | Removed wrapper; public entry contains its actual work. |
| ANSI/OEM input conversion repeated allocation/error handling | Changed: shared explicit-codepage conversion; OEM still selects CP_OEMCP and A calls still respect AreFileApisANSI. |
| Multiple source files/layers | Retained roles: path/state resolver, explicit-context operations, original API adapters and worker ownership. Combining files alone would not remove a responsibility. |
| Snapshot clones for search/device queries | Retained consistent multi-call views. Removing them or the pair lock would resurrect the demonstrated concurrent-directory mismatch; a smaller immutable snapshot is a separate measured optimization. |
| GLOBALROOT and component-wise short-name handling | Retained: changing backend spelling also changes root binding and alias behavior. No equivalent replacement has been runtime-proven. Not an application-name escape. |
| Default SearchPath order | Retained explicit current contract; changing order is a lookup-policy change, not formatting cleanup. Candidate order tests remain required. |
| Device names, console endpoints and OEM read-attribute retry | Retained original API semantics in the shared open core; retries use the same already-resolved backing name. |
| Current-process device-map query ABI and drive-type conversion | Retained compatibility boundary; not a replacement global device map. |
| Direct native execution versus shell service | Retained separate namespace semantics; only image/cwd are translated before asynchronous work, not arbitrary shell argument strings. |
| Explicit UNC/device paths, deferred rename and SUBST restrictions | Retained documented unsupported behavior; do not replace a clear failure with host-path bypass under the guise of cleanup. |
| COMMAND mixed host/guest resource calls | Retained the narrow registered mirror hooks; blanket macro substitution would also translate host resources. |
| Historical failed fixtures and exit diagnostic generation | Retained reproducibility evidence. Worker diagnostic object targets are EXCLUDE_FROM_ALL and the exit-trace target is opt-in; no evidence of these objects entering the normal product. No blanket claim that83 test files add runtime code. |
| Generic macro frameworks or automatic boot-media compensation | Not introduced. No filename allowlist, resource prewarm, SHELL rewrite or mapped-file host fallback. |

Initial core run passes all existing path/identity/error/device controls plus
absent configuration returning no context. Concurrent two-instance/four-thread
control passes; split-pair negative control fails with directory mismatch as
expected. Final test adds a literal empty [Drives] section and absent section.
Receipts live under build/private-drives/quality-cleanup. Cached product build
and final controls are in progress; S1 Full evidence is not S2 acceptance.

The cleanup is intentionally not described as a proven globally minimal
implementation. Fixed-capacity transient resolver buffers and full snapshots
remain optimization candidates; eliminating them requires measuring ownership
and failure-path complexity, not merely reducing line counts.

### S2 清理结论与架构边界

本次清理实际移除了重复实现和无效转发，没有增加一层通用框架：

- 无映射时不创建 guest 盘符上下文，也不注册 VM 文件系统状态。
- 每盘当前目录按字符串实际长度保存；复制上下文共用字符串复制函数，
  SUBST 缺省分支提前 continue，减少嵌套。
- 文件打开统一到显式 context 的 compat_guest_file_open。生产接口先选择
  当前 VM 上下文，再调用该核心；直接上下文调用也使用同一核心。
- OEM bind 的别名和 OEM open 的纯转发函数删除；ANSI/OEM 输入编码转换
  共用实现，调用方明确指定编码页。

路径解析负责 guest 名称到 backing 名称，文件操作负责调用宿主 API，
接口适配负责 ANSI/OEM 及原接口契约，worker 负责 VM 生命周期。
这四种职责仍然存在；把它们物理合并成一个文件不等于架构更简单。
文件打开之后的 ReadFile/WriteFile 使用已有 handle，不重复转换路径。

仍有条件分支，但必须区别其性质：DOS 设备名和 CONIN$/CONOUT$ 是设备
语义，OEM 只读打开的属性访问重试仍指向同一个已解析文件；它们不是
给某个程序或文件名提供的映射逃逸。UNC/device namespace、延迟重命名及
SUBST 的限制属于明确契约，不用宿主回退伪装支持。没有启动盘补偿、
COMMAND.COM 自动复制、SHELL 改写或资源预热例外。

并发快照和成对路径解析锁保留，因为负对照能观察到拆分解析导致的
目录错配。完整快照和固定容量临时缓冲仍有优化空间，不能把这次净减
行数当作全局最小实现的证明。短文件名逐组件处理及 GLOBALROOT 后端
也未在缺少等价证据时换成更短但语义不同的方案。

生产代码9文件增加100行、删除115行，净减15行；本次镜像源码改动为0。
测试调整集中在一个文件，补充 absent/empty [Drives] 与无相关 section
返回 NULL 上下文的对照。第一次新测试误把 INI cache flush 的返回值
作为成功断言而失败；改用独立文件的明确字节后通过。cached 产品构建
本身成功，组合脚本的 exit1来自该测试断言，不能写成产品构建失败。
原失败 core-final.log 与成功 core-retry.log 均保留。

runtime37 的两个发布位置在 Full 开始前同步。15项实际映射结果通过，
包括 DOS 正负对照、LFN、增加盘符、SUBST、Win31、双 VM 两种完成顺序、
双 worker、取消、强制退出、原生程序启动与 Win95 映射文件。
Win95 仍为 knownExitOne，不声明正常退出。Full 最终结果另附收据；
这里不把 S1 验证替代 S2，也不把未重跑的历史场景重新标记为 runtime37。
S2 Full completes33/33 distinct gates with runner exit0 and observed process
termination. Both published locations still match all13 component hashes;
all9 production source hashes match the build inventory. The
[final structured receipt](runtime37-cleanup-result.json) records the15 actual
mapping results, core/boundary controls, negative control, test-fixture failure
and package identity. Publication preceded Full; no S1 order exception is used.


## S3 raw disk protection and live FAT investigation

Owner request reopens T486 at S3 on983ac993a. The owner explicitly selects
live directory mapping, not an installation image with import/export. The
requested end goal is an actual Win95 installation including SYS-style
boot-sector operations. Rejecting physical disk I/O alone is not acceptance.

The original fixed-disk backend has two distinct identities: nt_fdisk_init
receives the DOS letter, but nt_fdisk_read/write receive an internal ordinal.
The retained table drive_letter is the correct identity for guarding reused
handles. nt_fdisk_init's NtOpenFile and get_fdisk_handle's CreateFile were
separate raw-volume opens; ordinary guest path mapping did not protect them.
Floppy initialization and cached-handle operations are analogous. DEM's
GETDPM fallback independently opens a raw volume for geometry. BIOS fixed-disk
host_fdisk_rd/wt currently return zero without host I/O. VCDEX absolute disk
read/write report failure; broader CD device controls are not newly claimed
as filesystem isolation.

The shared compat_guest_fs_raw_disk_allowed policy checks the selected VM
context, rejects selection errors, and rejects configured or private-SUBST
letters. Narrow original-owner hooks guard fixed/floppy native opens, cached
handle reuse, floppy media checks and the DEM raw-geometry fallback. There is
no executable-name inspection. MVDM-HOST-DIV-912 registers the original hooks.

The first default-token test launch disappeared without output or exit receipt;
no test result is inferred. The actual-token retry PID11892 completed with
exit0. Its fixture projects the original fixed/floppy handle and read/write/
verify/format function bodies, with every native volume open and data/control
operation replaced by counted test-only traps. Mapped and cached requests,
invalid selected contexts and SUBST are denied; unmapped/no-map controls reach
the traps, proving sensitivity. Only an owned-directory INI is really written.
Raw logs and source projection hashes live in build/private-drives/raw-boundary
and build/.ninja/msvc-x86-release/worker/oem-tests. This is backend evidence,
not yet original SYS or Win95 Setup acceptance.

### Live directory and virtual sector contract under design

FAT volume semantics require a consistent BPB, allocation chains, directory
entries and file contents; persisting sector zero alone does not provide that.
Reference: Microsoft's [FAT on-disk specification](https://www.pcjs.org/documents/papers/microsoft/MS_FAT_OVERVIEW_103-2000-12-06.pdf),
version1.03. No external implementation has been imported. Win95 media remain
read-only originals under O:/assets/mswindos/pwin95; runtime experiments must
use owned copies and isolated drive letters.

The proposed owner is a per-backing-root volume shared by VM contexts, separate
from per-VM cwd/SUBST. A filename is not a disk identity. Two letters naming the
same backing directory must not acquire divergent cluster maps. The raw path
must dispatch to this virtual volume before any native physical-volume path.
Unsupported or invalid virtual requests fail there, without native fallback.

Ordinary file calls and raw sector calls must share the same storage boundary.
Native ReadFile/WriteFile on already opened handles currently bypass path
resolution; adding only a sector cache would therefore be incorrect. Handle
ownership, data mutation, directory/size changes and asynchronous completion
need a coherent invalidation/serialization boundary. External host edits and
multiple workers must be reconciled or rejected as explicit conflicts, never
silently overwrite a newer view.

Required proof sequence: generated FAT read matches directory files; stable
cluster identity across ordinary writes/renames; raw data and metadata writes
become the corresponding directory contents; boot-sector write/readback and
restart persistence; interrupted and inconsistent metadata updates remain
recoverable; conflicting host writes cannot be silently lost. Only then run
unaltered SYS and Setup copies. No fake-success sector writes, program-name
branches, guest patches or inferred installation pass are admitted.

The concrete persistence location, supported initial FAT geometry and mutation
transaction boundaries are still being evaluated. This section is a design
constraint and investigation record, not a delivered virtual FAT implementation.


S3 P1 runtime38 passes the all26-letter mapped DOS boot control, with explicit
fixture-owned runtime files in the mapped runtime letter. The guest writes its
expected result and the worker exits; original raw disks are not needed.
Cached product build and eight library graphs pass.13 components match both
published locations (26 hashes). The [checkpoint receipt](raw-boundary-checkpoint.json)
records evidence; this ordinary P checkpoint does not close S3 or claim a new
Full result. The complete unchanged-baseline census is1355 non-guest files,
815 byte-identical,1111 exclusion-identical,244 differing,2040 points/35056
lines: delta+10 points/+25 lines.1746 guest files remain byte-identical.

The recovery-ladder comparison finds OpenNT nt/private/ntos/fastfat/sources
selects TARGETTYPE=DRIVER; fatprocs.h requires ntifs.h, IRP_CONTEXT and VCB.
Its allocation/cache/file machinery cannot be linked directly as a user-mode
live-directory backend without recreating the kernel/cache-manager contract.
The existing SoftPC host disk API supplies native volume I/O, not a directory
FAT projection. No other project's implementation is adopted.


## Actual Win95 Setup investigation supersedes the FAT-first prerequisite

Owner narrowed this step to measurement before implementation. The
[actual-media disk observation](win95-setup-disk-observation-zh.md) records
normal/ForceDOS startup, default ScanDisk and /IS controls. The earlier
full-coherence design remains a constraint if writable FAT is required,
not a demonstrated prerequisite for investigating or copying Setup files.


## Rebase onto main 10ccabc50

Owner requested replaying this independent worktree's feature commits on the
latest committed main baseline. The [rebase receipt](rebase-main.json) maps
all seven old/new commit identities and records the local backup ref. Main's
uncommitted changes are excluded; main remains untouched and no remote refs
are changed.

The COMMAND conflict preserves main's explicit standard-handle capture and
thread parameter together with the existing mapped-launch preparation guard.
Three CRLF lines introduced during conflict resolution are restored to main's
LF convention without changing behavior. Documentation indexes retain both
sets of entries; this worktree retains its own active packet. Published assets
remain exactly main's assets, not obsolete feature packages or the new build.

The cached full x64/x86/WOW32 build and isolated path-mapping boundary test
both exit zero. This verifies source integration and those path controls;
DOS/Win95 runtime and Full acceptance have not been rerun on this combination.
Earlier acceptance and census records retain their original package/source
scope. A later runtime delivery must identify and test the newly built package.


## Subsequent stack onto main 98cb3bdd8

Owner requested stacking the branch on the latest main commit again. Eight
commits were replayed from old base 10ccabc50 to 98cb3bdd8. Old tip 9ec6128a2
is retained by backup/private-drives-before-rebase-9ec6128a2. Main's files and
remote refs are untouched. Main's WOW32 target-scoped original include paths
already implement the required B/C isolation, so its implementation is retained
without the earlier branch directory-reset workaround. Both document indexes
are retained. Main's T486 closure is preserved and the independent historical
mapping closure is kept as m0-t486-private-drives-closure.md; its Current link
is updated. This collision does not merge the two unrelated task histories.

The release tree matches 98cb3bdd8 exactly. This is a source-history operation,
not a new package delivery. No build or runtime tests were rerun; the preceding
10ccabc50-based build/path results remain historical evidence only. Conflict,
ancestry, whitespace and documentation checks accompany the replay.


## Host quality repair after 51d6d4c18

Owner requests fixing the reviewed issues with clean, minimal boundaries.
[Quality repair receipt](quality-repair.json) records exact source identities
and the separate native-host and addon runtime evidence.

The mapped launch path retains the existing ANSI request ABI and RTL allocation.
One shared conversion helper requires a lossless round trip for both the host
image command and working directory. Best-fit/default-character changes return
ERROR_NO_UNICODE_TRANSLATION with no output. This deliberately rejects names
that the current ABI cannot represent; it is not a claim of Unicode launch support.
The tests retain ordinary direct/PATH/missing/spawn behavior and reject both
Chinese default-character and infinity-to-8 best-fit paths on ACP1252.

FAT refresh scans a candidate volume, checks enumeration completion and resizes
its chains before committing it. Failure discards the candidate. Shrinking and
deleting release tail clusters and retired nodes; growth reuses free clusters,
keeping surviving cluster identities. Overflow-free division checks capacity.
The fixed geometry's trailing partial cluster reads as unallocated zero bytes.
Diagnostic DOS path reads stay within each mapped byte and the segment boundary.
Native tests cover actual file shrink/truncate/delete/recreate and an injected
mid-enumeration failure with byte-exact state rollback. Existing real-file writes,
unsupported metadata rejection and separate-volume boot persistence remain tested.

The addon code is expanded into readable control flow, with separate scan,
chain-resize and commit responsibilities. No new provider framework, asynchronous
cache, guest agent or mirror intrusion is introduced. Candidate copying is a
bounded prototype transaction, not a multi-writer filesystem snapshot. Tests
still own isolated-root admission and [Volumes] configuration. Boot reload,
complete writable FAT and unified product volume provisioning remain outside
this repair. Earlier installation results are not relabelled as new acceptance.


## Rebase onto main 92cedeaac

Owner requests another source-only rebase, preserving a single feature commit.
Old head 547a14cad is retained by backup/private-drives-before-rebase-547a14cad.
Only docs/etc/README.md and Current conflict; both indexes and the independent
packet are preserved. Main's release tree is retained. No new build/runtime
acceptance is claimed. Governance rejects the historical independent T486 S3
identifier now that main includes the T487 closure: it expects T488 S1 or a
T487 reopening. This numbering collision is recorded, not fixed by inventing a
new task, renumbering historical evidence or weakening the checker.


## Rebase onto main ae92aac2f

Owner requests stacking the single feature commit on the latest main again.
Backup ref backup/private-drives-before-rebase-6f96de996 preserves the old tip.
Only indexes/Current conflict; both sets of evidence are retained. Main moves
test tools into test/integration/setup. Three private-drive callers now reference the moved
build-dos-identity, prepare-guest-ini and select-guest-launch scripts. Automatic
merges retain the same relocation in shared test consumers. Product source
is byte-identical to the prior tip; assets match main. No build/runtime tests
are rerun. The historical task-number governance collision remains as recorded
above; this source-only operation neither renumbers tasks nor modifies main.

Final baseline advances to c5969a1c2, a queue-only main follow-up observed
during final checking. Its replay is conflict-free.
