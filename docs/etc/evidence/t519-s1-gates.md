# NTVDM64 集成测试清单与分档建议

[专项审计](t519-s1.md) · 基于 f157be230b 的 t518s12b 全层回执。这里只记录现状和建议，未变更测试规则。

71 个注册名中有 1 个单元入口、58 个默认集成门禁和 12 个定向集成入口。耗时为各项墙钟秒数，并行项目不能直接相加。当前 Full 实测 1,443.565 秒。定向项未计入本次通过数。

建议保留分层范围，按是否依赖 9x 的运行环境或安装文件分档。全套共用一次构建、一份发布和一次提交推送。两项混合测试拆分时保留跨实例联合断言。定向入口保留独立选取能力，对照实际断言决定哪些应晋升，哪些已由组合测试覆盖。

[注册表](../../../test/environment-requirements.json) · [选择逻辑](../../../tools/audit/gate-plan.mjs) · [执行器](../../../tools/audit/Invoke-ProductVerification.mjs) · [正式回执摘要](t518-s12.md) · [独立脚本索引](t519-s1-scripts.md)

## 单元入口 · 小全套

| 门禁名 | 现有覆盖或建议拆分 | S12 秒 | 声明的环境要求 |
|---|---|---:|---|
| `unit-tests` | 分层单元检查，S12 共 1,050 项，覆盖 SPC386 和 SPC486 | 130.500 | 无额外声明 |

## 服务、前端与启动链 · 中全套

| 门禁名 | 现有覆盖或建议拆分 | S12 秒 | 声明的环境要求 |
|---|---|---:|---|
| `rpc` | 服务预留、RPC 连接、引导、拒绝、实例隔离和异常处理 | 25.345 | 无额外声明 |
| `native-worker` | 原生 worker 执行 | 6.558 | private-desktop |
| `nested-recovery` | 嵌套任务恢复 | 39.768 | private-desktop |
| `native-monitor` | NTMON 管理界面和实例 | 7.937 | private-desktop |
| `native-gui` | 原生 GUI 路由 | 9.465 | private-desktop |
| `version-negatives` | 版本不一致拒绝 | 1.426 | 无额外声明 |
| `session-isolation` | NTVWM 会话隔离 | 9.232 | private-desktop |
| `retirement-wiring` | 任务退役与资源回收 | 3.465 | private-desktop |
| `nested-window-handoff` | 嵌套窗口交接 | 9.891 | private-desktop |
| `modern-edit-return` | COMMAND 调用原生编辑器并返回 | 26.288 | private-desktop |
| `cooked-return` | 返回行编辑输入 | 3.848 | private-desktop |
| `rapid-relaunch` | 快速再次启动 | 3.905 | private-desktop |
| `interactive-relaunch` | 交互后再次启动 | 11.153 | private-desktop |

## DOS 和 Console · 中全套

| 门禁名 | 现有覆盖或建议拆分 | S12 秒 | 声明的环境要求 |
|---|---|---:|---|
| `Console-17` | Console 运行组 | 28.442 | private-desktop |
| `Window-17` | Window 运行组 | 27.251 | private-desktop |
| `console-input-batch` | Console 批量输入 | 0.776 | private-desktop |
| `strict-dir` | 严格目录输出 | 12.017 | private-desktop |
| `dos-install-drivers` | DOS 驱动安装与契约 | 8.137 | private-desktop |
| `dos-redirector-netapi` | DOS 重定向器和网络 API | 4.534 | private-desktop |
| `dos-vdd-devices` | DOS VDD 设备 | 2.591 | private-desktop |
| `mixed-batch-hooks` | 混合位数批处理和嵌套调用，默认仅 COMMAND + Console | 4.928 | private-desktop |
| `keyb-tsr-exit` | 键盘、驻留程序和退出 | 6.801 | private-desktop |
| `dos4gw-nesticle` | DOS4GW 保护模式应用 | 18.712 | private-desktop |
| `guest-lfn` | DOS 和 WOW 长文件名 | 3.790 | private-desktop |

## 介质、组件与音频 · 中全套

| 门禁名 | 现有覆盖或建议拆分 | S12 秒 | 声明的环境要求 |
|---|---|---:|---|
| `guest-media` | 客户机介质校验 | 5.034 | 无额外声明 |
| `ntvdm-export-ordinals` | NTVDM 和 WOW 的导出契约 | 0.467 | 无额外声明 |
| `ntvdmd-live` | NTVDMD 运行验证 | 3.018 | private-desktop |
| `library-boundary` | 库构建边界仅在 A/B 范围执行，公共 KVM 运行验证仅在 A 层 | 35.334 | 无额外声明 |
| `guest-audio` | 客户机音频输出和 Win16 多媒体定时器 | 10.253 | private-desktop、wave-output、midi-output |

## WOW · 中全套

| 门禁名 | 现有覆盖或建议拆分 | S12 秒 | 声明的环境要求 |
|---|---|---:|---|
| `wow-frontiers` | WOW 边界 | 65.702 | private-desktop |
| `wow-controls` | 控件 | 6.143 | private-desktop |
| `wow-window-borrow` | 窗口借用 | 7.722 | private-desktop |
| `wow-bitmap` | 位图 | 0.463 | private-desktop |
| `wow-window-lifetime` | 窗口生命周期 | 11.114 | private-desktop |
| `wow-messages` | 消息 | 48.850 | private-desktop |
| `wow-dde` | 动态数据交换 | 61.585 | private-desktop |
| `wow-ole-descriptors` | OLE 描述符 | 11.154 | private-desktop |
| `wow-guest-controls` | 客户机控件 API | 4.626 | private-desktop |
| `wow-native-launch` | Win16 启动原生程序 | 2.131 | private-desktop |
| `wow-sol-options` | 纸牌选项窗口 | 2.400 | private-desktop |

## Windows 3.x 和独立 DOS 驱动检查 · 中全套

| 门禁名 | 现有覆盖或建议拆分 | S12 秒 | 声明的环境要求 |
|---|---|---:|---|
| `win30-vdmboot-windowed-editors` | 3.0 增强模式，DOS 6.22 双编辑器 | 100.279 | private-desktop |
| `win31-vdmboot-windowed-editors` | 3.1 增强模式，DOS 6.22 双编辑器 | 89.399 | private-desktop |
| `win32-vdmboot-windowed-editors` | 中文 3.2 增强模式，DOS 6.22 双编辑器 | 91.047 | private-desktop |
| `win31-windowed-editors` | NTDOS 下 3.1 双编辑器 | 124.168 | private-desktop |
| `win30-enhanced` | 3.0 增强模式 | 31.566 | private-desktop，按配置检查音频 |
| `win31-standard` | 3.1 标准模式 | 28.904 | private-desktop，按配置检查音频 |
| `win31-desktop-audio` | 3.1 增强模式桌面、窗口与全屏往返、WAV、MIDI 和退出 | 121.702 | private-desktop、wave-output、midi-output |
| `w9xcore-sys-version` | 独立 DOS 驱动版本检查，不启动 9x | 30.967 | private-desktop |
| `w9xcore-sys-xms` | 独立 DOS 扩展内存检查，不启动 9x | 4.061 | private-desktop |

## 固定 Windows 9x 依赖 · 大全套增量

| 门禁名 | 现有覆盖或建议拆分 | S12 秒 | 声明的环境要求 |
|---|---|---:|---|
| `win95-vdmboot-windowed-editors` | 95 已装盘，增强模式双 VM、目录、长文件名、双编辑器和关机 | 165.685 | private-desktop |
| `win98-vdmboot-windowed-editors` | 98 已装盘，增强模式双 VM、目录、长文件名、双编辑器和关机 | 160.897 | private-desktop |
| `winme-vdmboot-windowed-editors` | Me 已装盘，增强模式双 VM、目录、长文件名、双编辑器和关机 | 297.813 | private-desktop |
| `win95-startup-audio` | 95 启动音频 | 24.791 | private-desktop、wave-output |
| `win98-startup-audio` | 98 启动音频 | 53.903 | private-desktop、wave-output |
| `winme-startup-audio` | Me 启动音频 | 32.556 | private-desktop、wave-output |
| `win95-desktop-audio` | 95 桌面、窗口与全屏往返、WAV、MIDI、RMM、IOS、PDB、卷查询、长文件名和退出 | 75.473 | private-desktop、wave-output、midi-output |

## 混合用例 · 拆为中和大

| 门禁名 | 现有覆盖或建议拆分 | S12 秒 | 声明的环境要求 |
|---|---|---:|---|
| `patch-relocation` | 中保留链接和 3.1 INI/GRP，大增 95 SYSTEM.DAT 的 MULTI_SZ | 11.173 | 无额外声明 |
| `w9xfat` | 中保留原生文件契约和四个 DOS 用例，大增 95 私有盘及五实例隔离联合断言 | 71.434 | private-desktop、wave-output |

## 非 9x 定向入口 · 中全套核对

| 门禁名 | 现有覆盖或建议拆分 | S12 秒 | 声明的环境要求 |
|---|---|---:|---|
| `win30-windowed-editors` | NTDOS 3.0 双编辑器，独立路径 | 仅定向 | private-desktop |
| `win31-enhanced` | 3.1 独立增强模式，逐条核对桌面组合测试 | 仅定向 | private-desktop，按配置检查音频 |
| `win31-audio` | 3.1 WAV 和 MIDI 单独组合 | 仅定向 | private-desktop、wave-output、midi-output |
| `win31-wav` | 3.1 WAV 定向播放 | 仅定向 | private-desktop、wave-output |
| `win31-midi` | 3.1 MIDI 定向播放 | 仅定向 | private-desktop、wave-output、midi-output |

## 9x 定向入口 · 大全套核对

| 门禁名 | 现有覆盖或建议拆分 | S12 秒 | 声明的环境要求 |
|---|---|---:|---|
| `win95-windowed-editors` | NTDOS 95 双编辑器，独立路径 | 仅定向 | private-desktop |
| `win98-windowed-editors` | NTDOS 98 双编辑器，独立路径 | 仅定向 | private-desktop |
| `winme-windowed-editors` | NTDOS Me 双编辑器，独立路径 | 仅定向 | private-desktop |
| `win95` | 95 独立桌面，逐条核对桌面组合测试 | 仅定向 | private-desktop、wave-output |
| `win95-audio` | 95 WAV 和 MIDI 单独组合 | 仅定向 | private-desktop、wave-output、midi-output |
| `win95-wav` | 95 WAV 定向播放 | 仅定向 | private-desktop、wave-output |
| `win95-midi` | 95 MIDI 定向播放 | 仅定向 | private-desktop、wave-output、midi-output |

## 需要单独对账的范围

- 当前 Full 不涵盖所有单独可运行脚本。六版 DOS 启动和返回、旧路径多任务组合、9x 安装等都需要逐项记录归属。
- 3.x 和 9x 编辑器通过，不能代替桌面音频、独立冷启动、完整安装、最终磁盘同步和重启。
- 中全套可保留只在 DOS 内运行的 W9XCORE 检查。安装盘读取、9x 启动音频、桌面和 9x 私有盘联合行为放入大全套增量。
- 保留手工前台、共享剪贴板、安装和性能专项的明确入口及运行条件。普通可编程的独立运行检查应按依赖归档，不能仅凭文件名推算是否已覆盖。
