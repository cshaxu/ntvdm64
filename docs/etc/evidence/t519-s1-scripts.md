# T519 S1 集成脚本索引

[审计报告](t519-s1.md) · [注册门禁和耗时](t519-s1-gates.md)

f157be230b 下逐目录列出 test/integration 中的 373 个受控脚本文件。其中 305 份 MJS、51 份 CMD、15 份 BAT，另有 1 份 CJS 坐标诊断和 1 份 JS 占用查询。
“直引”仅表示执行器源码包含唯一同名文件名。间接调用、动态拼接、仅定向选取均须再按参数核实。
每行是脚本的初步处置归类，允许在按用例拆分时改变。文件数不计作通过数。

| 初步处置 | 文件数 | 审计口径 |
| --- | ---: | --- |
| 中候选 | 131 | 主机、DOS、WOW、早期 Windows 或独立驱动功能，逐项映射断言再去重 |
| 大增量 | 18 | 依赖 9x 的系统或原始数据，拆出纯宿主子项 |
| 拆分 | 14 | 同一入口兼有多种模式、系统或未覆盖参数 |
| 对账 | 6 | 优先核实已有覆盖，保留独立断言 |
| 专项 | 37 | 安装、计时、参考机、外部设备、真实交互或诊断，分离确定性子项 |
| 工具 | 42 | 构建、发布、校验或测试框架，按责任归入相应检查 |
| 配套 | 125 | 准备、夹具、观测、解析、客体命令或复用模块，随消费入口验收 |

## test/integration

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [Verify-BrokerResourceAttachment.mjs](../../../test/integration/Verify-BrokerResourceAttachment.mjs) | 中候选 |  |
| [Verify-CommandExitStatus.mjs](../../../test/integration/Verify-CommandExitStatus.mjs) | 中候选 | 是 |

## test/integration/addon

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [machine.mjs](../../../test/integration/addon/machine.mjs) | 专项 |  |
| [verify-machine.mjs](../../../test/integration/addon/verify-machine.mjs) | 专项 |  |

## test/integration/audio-output

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [startup-levels.mjs](../../../test/integration/audio-output/startup-levels.mjs) | 配套 |  |

## test/integration/broker

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [verify-broker-packages.mjs](../../../test/integration/broker/verify-broker-packages.mjs) | 中候选 | 是 |
| [verify-original-server-lifecycle.mjs](../../../test/integration/broker/verify-original-server-lifecycle.mjs) | 对账 |  |

## test/integration

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [check-nesticle-frames.mjs](../../../test/integration/check-nesticle-frames.mjs) | 配套 |  |

## test/integration/dos

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [dos-native-dos-loss.bat](../../../test/integration/dos/dos-native-dos-loss.bat) | 配套 |  |
| [dos-native-loss.bat](../../../test/integration/dos/dos-native-loss.bat) | 配套 |  |
| [dos-nonzero-continue.bat](../../../test/integration/dos/dos-nonzero-continue.bat) | 配套 |  |
| [dos-nonzero-native.bat](../../../test/integration/dos/dos-nonzero-native.bat) | 配套 |  |
| [dos-observation-resume.bat](../../../test/integration/dos/dos-observation-resume.bat) | 配套 |  |

## test/integration/dpmi

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [dpmi_debug_lifetime.bat](../../../test/integration/dpmi/dpmi_debug_lifetime.bat) | 配套 |  |
| [dpmi_pm_lifetime.bat](../../../test/integration/dpmi/dpmi_pm_lifetime.bat) | 配套 |  |
| [dpmi_tsr_lifetime.bat](../../../test/integration/dpmi/dpmi_tsr_lifetime.bat) | 配套 |  |

## test/integration

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [frontend-chain-plan.mjs](../../../test/integration/frontend-chain-plan.mjs) | 配套 |  |

## test/integration/lfncmp95

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [read-result.mjs](../../../test/integration/lfncmp95/read-result.mjs) | 配套 |  |
| [verify-jft-lifecycle.mjs](../../../test/integration/lfncmp95/verify-jft-lifecycle.mjs) | 大增量 |  |
| [verify-jft-migration.mjs](../../../test/integration/lfncmp95/verify-jft-migration.mjs) | 中候选 |  |
| [verify-win9x-api.mjs](../../../test/integration/lfncmp95/verify-win9x-api.mjs) | 大增量 |  |

## test/integration

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [measure-early-desktop.mjs](../../../test/integration/measure-early-desktop.mjs) | 专项 |  |

## test/integration/mixed-batch

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [mixed_batch.bat](../../../test/integration/mixed-batch/mixed_batch.bat) | 配套 |  |
| [mixed_batch_child.bat](../../../test/integration/mixed-batch/mixed_batch_child.bat) | 配套 |  |
| [mixed_batch_native.bat](../../../test/integration/mixed-batch/mixed_batch_native.bat) | 配套 |  |
| [mixed_batch_search.bat](../../../test/integration/mixed-batch/mixed_batch_search.bat) | 配套 |  |
| [mixed_batch_wow.bat](../../../test/integration/mixed-batch/mixed_batch_wow.bat) | 配套 |  |

## test/integration/multitask

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [scheduling-witness.cmd](../../../test/integration/multitask/scheduling-witness.cmd) | 配套 |  |
| [verify-win31-profile-witness.mjs](../../../test/integration/multitask/verify-win31-profile-witness.mjs) | 专项 |  |
| [verify-win31-setup-modes.mjs](../../../test/integration/multitask/verify-win31-setup-modes.mjs) | 专项 |  |
| [verify-win95-guest-only.mjs](../../../test/integration/multitask/verify-win95-guest-only.mjs) | 大增量 |  |
| [verify-win95-launch-matrix.mjs](../../../test/integration/multitask/verify-win95-launch-matrix.mjs) | 大增量 |  |
| [windows-scheduling.mjs](../../../test/integration/multitask/windows-scheduling.mjs) | 配套 |  |

## test/integration/native-console

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [frontend-gui-boundary.cmd](../../../test/integration/native-console/frontend-gui-boundary.cmd) | 配套 |  |
| [frontend-segments.cmd](../../../test/integration/native-console/frontend-segments.cmd) | 配套 |  |
| [native-console-nested.cmd](../../../test/integration/native-console/native-console-nested.cmd) | 配套 |  |
| [native_guest_output.bat](../../../test/integration/native-console/native_guest_output.bat) | 配套 |  |

## test/integration/nls

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [run-windows.mjs](../../../test/integration/nls/run-windows.mjs) | 拆分 |  |
| [verify.mjs](../../../test/integration/nls/verify.mjs) | 中候选 |  |

## test/integration/ntsrv

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [service-fixture-cases.mjs](../../../test/integration/ntsrv/service-fixture-cases.mjs) | 配套 |  |
| [verify-service-fixtures.mjs](../../../test/integration/ntsrv/verify-service-fixtures.mjs) | 中候选 | 是 |

## test/integration/ntvdm64-386

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [assert-pointer-frames.mjs](../../../test/integration/ntvdm64-386/assert-pointer-frames.mjs) | 配套 |  |
| [build-vm-identity.mjs](../../../test/integration/ntvdm64-386/build-vm-identity.mjs) | 配套 |  |
| [editor-fullscreen-probe.mjs](../../../test/integration/ntvdm64-386/editor-fullscreen-probe.mjs) | 配套 |  |
| [safe-power-off.mjs](../../../test/integration/ntvdm64-386/safe-power-off.mjs) | 配套 |  |
| [verify-mouse-coordinates-guest.cjs](../../../test/integration/ntvdm64-386/verify-mouse-coordinates-guest.cjs) | 专项 |  |
| [verify-win31-editors.mjs](../../../test/integration/ntvdm64-386/verify-win31-editors.mjs) | 中候选 |  |
| [verify-win31-identity-receipts.mjs](../../../test/integration/ntvdm64-386/verify-win31-identity-receipts.mjs) | 对账 |  |
| [verify-win31-identity.mjs](../../../test/integration/ntvdm64-386/verify-win31-identity.mjs) | 中候选 |  |
| [verify-win95-editors.mjs](../../../test/integration/ntvdm64-386/verify-win95-editors.mjs) | 拆分 | 是 |
| [verify-win95-identity.mjs](../../../test/integration/ntvdm64-386/verify-win95-identity.mjs) | 大增量 |  |
| [vm-identity-receipts.mjs](../../../test/integration/ntvdm64-386/vm-identity-receipts.mjs) | 配套 |  |
| [win31-lifecycle-watch.mjs](../../../test/integration/ntvdm64-386/win31-lifecycle-watch.mjs) | 配套 |  |
| [windowed-editor-frame.mjs](../../../test/integration/ntvdm64-386/windowed-editor-frame.mjs) | 配套 |  |

## test/integration/observation

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [analyze-dos-identity-probe.mjs](../../../test/integration/observation/analyze-dos-identity-probe.mjs) | 配套 |  |
| [audit-dos-console-build-surface.mjs](../../../test/integration/observation/audit-dos-console-build-surface.mjs) | 工具 |  |
| [audit-mouse-driver.mjs](../../../test/integration/observation/audit-mouse-driver.mjs) | 工具 |  |
| [build-mouse-driver-fixtures.mjs](../../../test/integration/observation/build-mouse-driver-fixtures.mjs) | 配套 |  |
| [build-win95-probe.mjs](../../../test/integration/observation/build-win95-probe.mjs) | 配套 |  |
| [build-wow-diagnostic.mjs](../../../test/integration/observation/build-wow-diagnostic.mjs) | 配套 |  |
| [capture-ntmon-live-view.mjs](../../../test/integration/observation/capture-ntmon-live-view.mjs) | 配套 |  |
| [ccpu-link-image.mjs](../../../test/integration/observation/ccpu-link-image.mjs) | 配套 |  |
| [extract-win95-logo.mjs](../../../test/integration/observation/extract-win95-logo.mjs) | 配套 |  |
| [find-guest-copy-users.js](../../../test/integration/observation/find-guest-copy-users.js) | 配套 |  |
| [guest-archive.mjs](../../../test/integration/observation/guest-archive.mjs) | 配套 |  |
| [inspect-win31-ne.mjs](../../../test/integration/observation/inspect-win31-ne.mjs) | 专项 |  |
| [inspect-win386-dosmgr.mjs](../../../test/integration/observation/inspect-win386-dosmgr.mjs) | 专项 |  |
| [logon-environment.mjs](../../../test/integration/observation/logon-environment.mjs) | 配套 |  |
| [measure-native.mjs](../../../test/integration/observation/measure-native.mjs) | 专项 |  |
| [ne-image.mjs](../../../test/integration/observation/ne-image.mjs) | 配套 |  |
| [observe-ccpu-header-selection.mjs](../../../test/integration/observation/observe-ccpu-header-selection.mjs) | 配套 |  |
| [observe-win31-enhanced.mjs](../../../test/integration/observation/observe-win31-enhanced.mjs) | 配套 |  |
| [observe-wow-frontiers.mjs](../../../test/integration/observation/observe-wow-frontiers.mjs) | 中候选 | 是 |
| [pe-image.mjs](../../../test/integration/observation/pe-image.mjs) | 配套 | 是 |
| [performance-evidence.mjs](../../../test/integration/observation/performance-evidence.mjs) | 专项 |  |
| [pinned-test-process.mjs](../../../test/integration/observation/pinned-test-process.mjs) | 配套 |  |
| [prepare-mouse-fixtures.mjs](../../../test/integration/observation/prepare-mouse-fixtures.mjs) | 配套 |  |
| [print-witness.mjs](../../../test/integration/observation/print-witness.mjs) | 配套 |  |
| [private-desktop-windows.mjs](../../../test/integration/observation/private-desktop-windows.mjs) | 配套 |  |
| [read-ccpu-paged.mjs](../../../test/integration/observation/read-ccpu-paged.mjs) | 配套 |  |
| [read-keyboard-observation.mjs](../../../test/integration/observation/read-keyboard-observation.mjs) | 配套 |  |
| [rgb-png.mjs](../../../test/integration/observation/rgb-png.mjs) | 配套 |  |
| [runtime-package.mjs](../../../test/integration/observation/runtime-package.mjs) | 配套 | 是 |
| [stage-package.mjs](../../../test/integration/observation/stage-package.mjs) | 配套 |  |
| [summarize-frame-codepage-comparison.mjs](../../../test/integration/observation/summarize-frame-codepage-comparison.mjs) | 专项 |  |
| [summarize-wow-callback-cost.mjs](../../../test/integration/observation/summarize-wow-callback-cost.mjs) | 专项 |  |
| [summarize-wow-callback-samples.mjs](../../../test/integration/observation/summarize-wow-callback-samples.mjs) | 专项 |  |
| [summarize-wow-mine-latency.mjs](../../../test/integration/observation/summarize-wow-mine-latency.mjs) | 专项 |  |
| [test-input-event.mjs](../../../test/integration/observation/test-input-event.mjs) | 工具 |  |
| [verify-ccpu-execution-fixtures.mjs](../../../test/integration/observation/verify-ccpu-execution-fixtures.mjs) | 工具 |  |
| [verify-ccpu-linked-image.mjs](../../../test/integration/observation/verify-ccpu-linked-image.mjs) | 专项 |  |
| [verify-cleanup-identity.mjs](../../../test/integration/observation/verify-cleanup-identity.mjs) | 工具 |  |
| [verify-command-performance.mjs](../../../test/integration/observation/verify-command-performance.mjs) | 专项 |  |
| [verify-console-contracts.mjs](../../../test/integration/observation/verify-console-contracts.mjs) | 中候选 |  |
| [verify-console-input-batch.mjs](../../../test/integration/observation/verify-console-input-batch.mjs) | 中候选 | 是 |
| [verify-cpu-contracts.mjs](../../../test/integration/observation/verify-cpu-contracts.mjs) | 工具 |  |
| [verify-dos-identity-pair.mjs](../../../test/integration/observation/verify-dos-identity-pair.mjs) | 中候选 |  |
| [verify-dos-source-contracts.mjs](../../../test/integration/observation/verify-dos-source-contracts.mjs) | 工具 |  |
| [verify-guest-media.mjs](../../../test/integration/observation/verify-guest-media.mjs) | 中候选 | 是 |
| [verify-input-source-handoff.mjs](../../../test/integration/observation/verify-input-source-handoff.mjs) | 中候选 |  |
| [verify-media-owner.mjs](../../../test/integration/observation/verify-media-owner.mjs) | 工具 |  |
| [verify-native-acquisition-interval.mjs](../../../test/integration/observation/verify-native-acquisition-interval.mjs) | 中候选 |  |
| [verify-native-console-reference.mjs](../../../test/integration/observation/verify-native-console-reference.mjs) | 专项 |  |
| [verify-native-fixture-exceptions.mjs](../../../test/integration/observation/verify-native-fixture-exceptions.mjs) | 中候选 |  |
| [verify-native-frontend.mjs](../../../test/integration/observation/verify-native-frontend.mjs) | 中候选 |  |
| [verify-native-launcher-abi.mjs](../../../test/integration/observation/verify-native-launcher-abi.mjs) | 中候选 |  |
| [verify-native-observers.mjs](../../../test/integration/observation/verify-native-observers.mjs) | 对账 |  |
| [verify-native-payload-checks.mjs](../../../test/integration/observation/verify-native-payload-checks.mjs) | 中候选 |  |
| [verify-ntvdm-export-ordinals.mjs](../../../test/integration/observation/verify-ntvdm-export-ordinals.mjs) | 中候选 | 是 |
| [verify-ntvwm-modern-edit-mouse.mjs](../../../test/integration/observation/verify-ntvwm-modern-edit-mouse.mjs) | 中候选 |  |
| [verify-owned-guest-cleanup.mjs](../../../test/integration/observation/verify-owned-guest-cleanup.mjs) | 工具 |  |
| [verify-package-resources.mjs](../../../test/integration/observation/verify-package-resources.mjs) | 工具 |  |
| [verify-pe-bindings.mjs](../../../test/integration/observation/verify-pe-bindings.mjs) | 工具 |  |
| [verify-softpc-object-contract.mjs](../../../test/integration/observation/verify-softpc-object-contract.mjs) | 工具 |  |
| [verify-startup-modal-observer.mjs](../../../test/integration/observation/verify-startup-modal-observer.mjs) | 中候选 |  |
| [verify-system32-package-staging.mjs](../../../test/integration/observation/verify-system32-package-staging.mjs) | 对账 |  |
| [verify-test-input-preparation.mjs](../../../test/integration/observation/verify-test-input-preparation.mjs) | 工具 |  |
| [verify-twelve-chain-records.mjs](../../../test/integration/observation/verify-twelve-chain-records.mjs) | 配套 |  |
| [verify-w9x-mouse.mjs](../../../test/integration/observation/verify-w9x-mouse.mjs) | 大增量 |  |
| [verify-win31-mouse-reports.mjs](../../../test/integration/observation/verify-win31-mouse-reports.mjs) | 配套 |  |
| [verify-win95-paging-result.mjs](../../../test/integration/observation/verify-win95-paging-result.mjs) | 大增量 |  |
| [verify-win95-setup-stage.mjs](../../../test/integration/observation/verify-win95-setup-stage.mjs) | 专项 |  |
| [verify-wow-cleanup-bounds.mjs](../../../test/integration/observation/verify-wow-cleanup-bounds.mjs) | 中候选 |  |
| [verify-wow-client-view-translation-contract.mjs](../../../test/integration/observation/verify-wow-client-view-translation-contract.mjs) | 中候选 |  |
| [verify-wow-control-boundaries.mjs](../../../test/integration/observation/verify-wow-control-boundaries.mjs) | 中候选 | 是 |
| [verify-wow-creation-boundaries.mjs](../../../test/integration/observation/verify-wow-creation-boundaries.mjs) | 中候选 |  |
| [verify-wow-diagnostic-stage.mjs](../../../test/integration/observation/verify-wow-diagnostic-stage.mjs) | 中候选 |  |
| [verify-wow-menus.mjs](../../../test/integration/observation/verify-wow-menus.mjs) | 中候选 |  |
| [verify-wow-message-capture.mjs](../../../test/integration/observation/verify-wow-message-capture.mjs) | 中候选 |  |
| [verify-wow-message-construction.mjs](../../../test/integration/observation/verify-wow-message-construction.mjs) | 中候选 |  |
| [verify-wow-native-query-contract.mjs](../../../test/integration/observation/verify-wow-native-query-contract.mjs) | 中候选 |  |
| [verify-wow-native-slot-group.mjs](../../../test/integration/observation/verify-wow-native-slot-group.mjs) | 中候选 |  |
| [verify-wow-output-composition.mjs](../../../test/integration/observation/verify-wow-output-composition.mjs) | 中候选 |  |
| [verify-wow-print-provider.mjs](../../../test/integration/observation/verify-wow-print-provider.mjs) | 专项 |  |
| [verify-wow-receipts.mjs](../../../test/integration/observation/verify-wow-receipts.mjs) | 配套 |  |
| [verify-wow-reply-payload.mjs](../../../test/integration/observation/verify-wow-reply-payload.mjs) | 中候选 |  |
| [verify-wow-selected-fixtures.mjs](../../../test/integration/observation/verify-wow-selected-fixtures.mjs) | 中候选 |  |
| [verify-wow-spool-profile.mjs](../../../test/integration/observation/verify-wow-spool-profile.mjs) | 专项 |  |
| [verify-wow-task-host.mjs](../../../test/integration/observation/verify-wow-task-host.mjs) | 中候选 |  |
| [verify-wow-task-lifecycle.mjs](../../../test/integration/observation/verify-wow-task-lifecycle.mjs) | 中候选 | 是 |
| [verify-wow-user-callback-abi.mjs](../../../test/integration/observation/verify-wow-user-callback-abi.mjs) | 中候选 |  |
| [verify-wow32-client-view-gap.mjs](../../../test/integration/observation/verify-wow32-client-view-gap.mjs) | 专项 |  |
| [verify-wow32-dynamic-host-surface.mjs](../../../test/integration/observation/verify-wow32-dynamic-host-surface.mjs) | 中候选 |  |
| [verify-wow32-registration-surface.mjs](../../../test/integration/observation/verify-wow32-registration-surface.mjs) | 中候选 |  |
| [w9x-indicator.mjs](../../../test/integration/observation/w9x-indicator.mjs) | 配套 |  |
| [win95-bootlogo-sampling.mjs](../../../test/integration/observation/win95-bootlogo-sampling.mjs) | 配套 |  |
| [wow-mine-session.mjs](../../../test/integration/observation/wow-mine-session.mjs) | 配套 |  |
| [xms_repeat.bat](../../../test/integration/observation/xms_repeat.bat) | 配套 |  |

## test/integration

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [prepare-guest-probe-copy.mjs](../../../test/integration/prepare-guest-probe-copy.mjs) | 配套 | 是 |
| [prepare-guest-probes.mjs](../../../test/integration/prepare-guest-probes.mjs) | 配套 |  |

## test/integration/private-drives

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [build-device-map-query.cmd](../../../test/integration/private-drives/build-device-map-query.cmd) | 配套 |  |
| [build-fat-addon.cmd](../../../test/integration/private-drives/build-fat-addon.cmd) | 配套 | 是 |
| [build-guest-paths.cmd](../../../test/integration/private-drives/build-guest-paths.cmd) | 配套 |  |
| [build-guest.cmd](../../../test/integration/private-drives/build-guest.cmd) | 配套 |  |
| [build-native-launch.cmd](../../../test/integration/private-drives/build-native-launch.cmd) | 配套 |  |
| [build-native-pair.cmd](../../../test/integration/private-drives/build-native-pair.cmd) | 配套 |  |
| [build-nested-map.cmd](../../../test/integration/private-drives/build-nested-map.cmd) | 配套 |  |
| [build-niddb-drives.cmd](../../../test/integration/private-drives/build-niddb-drives.cmd) | 配套 |  |
| [build-niddb-selector.cmd](../../../test/integration/private-drives/build-niddb-selector.cmd) | 配套 |  |
| [build-ordered-command.cmd](../../../test/integration/private-drives/build-ordered-command.cmd) | 配套 |  |
| [build-path-boundary.cmd](../../../test/integration/private-drives/build-path-boundary.cmd) | 配套 |  |
| [build-retire.cmd](../../../test/integration/private-drives/build-retire.cmd) | 配套 |  |
| [build-search-native.cmd](../../../test/integration/private-drives/build-search-native.cmd) | 配套 |  |
| [build-setup-stage2.cmd](../../../test/integration/private-drives/build-setup-stage2.cmd) | 配套 |  |
| [build-snapshot.cmd](../../../test/integration/private-drives/build-snapshot.cmd) | 配套 |  |
| [copy-win31-package.cmd](../../../test/integration/private-drives/copy-win31-package.cmd) | 配套 |  |
| [create-win31-profile.cmd](../../../test/integration/private-drives/create-win31-profile.cmd) | 配套 |  |
| [disable-setup-vxds.mjs](../../../test/integration/private-drives/disable-setup-vxds.mjs) | 配套 |  |
| [enable-instance.cmd](../../../test/integration/private-drives/enable-instance.cmd) | 配套 |  |
| [observe-private-dos.mjs](../../../test/integration/private-drives/observe-private-dos.mjs) | 配套 |  |
| [observe-win95-exit.mjs](../../../test/integration/private-drives/observe-win95-exit.mjs) | 配套 |  |
| [prepare-cancel.cmd](../../../test/integration/private-drives/prepare-cancel.cmd) | 配套 |  |
| [prepare-search-pif.cmd](../../../test/integration/private-drives/prepare-search-pif.cmd) | 配套 |  |
| [prepare-vm-pair.cmd](../../../test/integration/private-drives/prepare-vm-pair.cmd) | 配套 |  |
| [run-bootlogo.mjs](../../../test/integration/private-drives/run-bootlogo.mjs) | 大增量 |  |
| [run-dos-version.mjs](../../../test/integration/private-drives/run-dos-version.mjs) | 中候选 | 是 |
| [run-dos.mjs](../../../test/integration/private-drives/run-dos.mjs) | 中候选 |  |
| [run-multivol.mjs](../../../test/integration/private-drives/run-multivol.mjs) | 中候选 | 是 |
| [run-setup-stage2.mjs](../../../test/integration/private-drives/run-setup-stage2.mjs) | 专项 |  |
| [run-win31.mjs](../../../test/integration/private-drives/run-win31.mjs) | 中候选 |  |
| [run-win95.mjs](../../../test/integration/private-drives/run-win95.mjs) | 大增量 | 是 |
| [run-worker-pair.mjs](../../../test/integration/private-drives/run-worker-pair.mjs) | 中候选 |  |
| [run-xms.mjs](../../../test/integration/private-drives/run-xms.mjs) | 中候选 | 是 |
| [verify-mouse-click-order.mjs](../../../test/integration/private-drives/verify-mouse-click-order.mjs) | 大增量 |  |

## test/integration

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [run-prepared-windows-desktop.mjs](../../../test/integration/run-prepared-windows-desktop.mjs) | 配套 |  |

## test/integration/setup

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [build-dos-identity.cmd](../../../test/integration/setup/build-dos-identity.cmd) | 配套 |  |
| [build-memory-probes.cmd](../../../test/integration/setup/build-memory-probes.cmd) | 配套 |  |
| [build-vm-identity.cmd](../../../test/integration/setup/build-vm-identity.cmd) | 配套 |  |
| [build-win31-editor.cmd](../../../test/integration/setup/build-win31-editor.cmd) | 配套 |  |
| [build-win95-editor.cmd](../../../test/integration/setup/build-win95-editor.cmd) | 配套 |  |
| [build-win95-machine-tests.cmd](../../../test/integration/setup/build-win95-machine-tests.cmd) | 配套 |  |
| [build-wow-app-probe.cmd](../../../test/integration/setup/build-wow-app-probe.cmd) | 配套 |  |
| [create-guest-probe.cmd](../../../test/integration/setup/create-guest-probe.cmd) | 配套 |  |
| [explicit-vmd.mjs](../../../test/integration/setup/explicit-vmd.mjs) | 配套 |  |
| [prepare-dos-identity.cmd](../../../test/integration/setup/prepare-dos-identity.cmd) | 配套 |  |
| [prepare-ems-test.cmd](../../../test/integration/setup/prepare-ems-test.cmd) | 配套 |  |
| [prepare-guest-ini.cmd](../../../test/integration/setup/prepare-guest-ini.cmd) | 配套 |  |
| [prepare-guest-witness.cmd](../../../test/integration/setup/prepare-guest-witness.cmd) | 配套 |  |
| [prepare-keyboard-test.cmd](../../../test/integration/setup/prepare-keyboard-test.cmd) | 配套 |  |
| [prepare-memory-pif.cmd](../../../test/integration/setup/prepare-memory-pif.cmd) | 配套 |  |
| [prepare-progman-test.cmd](../../../test/integration/setup/prepare-progman-test.cmd) | 配套 |  |
| [prepare-test-inputs.cmd](../../../test/integration/setup/prepare-test-inputs.cmd) | 配套 | 是 |
| [prepare-win31-editors.cmd](../../../test/integration/setup/prepare-win31-editors.cmd) | 配套 |  |
| [prepare-win31-matrix.cmd](../../../test/integration/setup/prepare-win31-matrix.cmd) | 配套 |  |
| [prepare-win95-patch.cmd](../../../test/integration/setup/prepare-win95-patch.cmd) | 配套 |  |
| [prepare-wow-diagnostic.cmd](../../../test/integration/setup/prepare-wow-diagnostic.cmd) | 配套 |  |
| [reapply-win95-test-launch.cmd](../../../test/integration/setup/reapply-win95-test-launch.cmd) | 配套 |  |
| [rebase-guest-paths.cmd](../../../test/integration/setup/rebase-guest-paths.cmd) | 配套 |  |
| [relocate-guest-hives.cmd](../../../test/integration/setup/relocate-guest-hives.cmd) | 配套 |  |
| [select-guest-launch.cmd](../../../test/integration/setup/select-guest-launch.cmd) | 配套 |  |
| [stage-system32.cmd](../../../test/integration/setup/stage-system32.cmd) | 配套 |  |
| [stage-win9x.mjs](../../../test/integration/setup/stage-win9x.mjs) | 配套 |  |
| [verify-disabled-vxd.mjs](../../../test/integration/setup/verify-disabled-vxd.mjs) | 大增量 |  |
| [verify-guest-launch-inputs.mjs](../../../test/integration/setup/verify-guest-launch-inputs.mjs) | 中候选 |  |
| [verify-guest-path-preparation.mjs](../../../test/integration/setup/verify-guest-path-preparation.mjs) | 中候选 |  |
| [verify-win31-preparation.mjs](../../../test/integration/setup/verify-win31-preparation.mjs) | 中候选 |  |
| [verify-win31-probe-paths.mjs](../../../test/integration/setup/verify-win31-probe-paths.mjs) | 配套 |  |
| [verify-win31-profile.mjs](../../../test/integration/setup/verify-win31-profile.mjs) | 中候选 |  |
| [win9x-cpu.mjs](../../../test/integration/setup/win9x-cpu.mjs) | 配套 |  |

## test/integration/tools/addon-publication

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [verify-addon-publication.mjs](../../../test/integration/tools/addon-publication/verify-addon-publication.mjs) | 工具 |  |

## test/integration/tools/audit

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [Verify-ProductVersions.mjs](../../../test/integration/tools/audit/Verify-ProductVersions.mjs) | 工具 | 是 |
| [verify-base-rpc-client-split.mjs](../../../test/integration/tools/audit/verify-base-rpc-client-split.mjs) | 工具 |  |
| [verify-basesrv-source-ownership.mjs](../../../test/integration/tools/audit/verify-basesrv-source-ownership.mjs) | 工具 |  |
| [verify-frontend-link-ownership.mjs](../../../test/integration/tools/audit/verify-frontend-link-ownership.mjs) | 工具 |  |
| [verify-generated-input-stability.mjs](../../../test/integration/tools/audit/verify-generated-input-stability.mjs) | 工具 |  |
| [verify-guest-memory-boundary.mjs](../../../test/integration/tools/audit/verify-guest-memory-boundary.mjs) | 工具 |  |
| [verify-native-hook-context-ownership.mjs](../../../test/integration/tools/audit/verify-native-hook-context-ownership.mjs) | 工具 |  |
| [verify-native-hook-installer-ownership.mjs](../../../test/integration/tools/audit/verify-native-hook-installer-ownership.mjs) | 工具 |  |
| [verify-nonworker-compiler-closure.mjs](../../../test/integration/tools/audit/verify-nonworker-compiler-closure.mjs) | 工具 |  |
| [verify-process-hook-product-maps.mjs](../../../test/integration/tools/audit/verify-process-hook-product-maps.mjs) | 工具 |  |
| [verify-worker-thread-boundary.mjs](../../../test/integration/tools/audit/verify-worker-thread-boundary.mjs) | 工具 |  |
| [verify-wow-shared-boundary.mjs](../../../test/integration/tools/audit/verify-wow-shared-boundary.mjs) | 工具 |  |

## test/integration/tools/build

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [Test-AddonBackdatedInputs.mjs](../../../test/integration/tools/build/Test-AddonBackdatedInputs.mjs) | 工具 |  |
| [Test-BuildHygiene.mjs](../../../test/integration/tools/build/Test-BuildHygiene.mjs) | 工具 |  |
| [Test-PublicationBoundary.mjs](../../../test/integration/tools/build/Test-PublicationBoundary.mjs) | 工具 |  |
| [verify-build-tools.mjs](../../../test/integration/tools/build/verify-build-tools.mjs) | 工具 |  |
| [verify-cmd-dependencies.mjs](../../../test/integration/tools/build/verify-cmd-dependencies.mjs) | 工具 |  |
| [verify-migrated-generators.mjs](../../../test/integration/tools/build/verify-migrated-generators.mjs) | 工具 |  |
| [verify-product-build.mjs](../../../test/integration/tools/build/verify-product-build.mjs) | 工具 |  |
| [verify-publication-transaction.mjs](../../../test/integration/tools/build/verify-publication-transaction.mjs) | 工具 |  |
| [verify-setver-xp-identity.mjs](../../../test/integration/tools/build/verify-setver-xp-identity.mjs) | 工具 |  |

## test/integration/tools/guest-ini

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [verify-driver-policy.mjs](../../../test/integration/tools/guest-ini/verify-driver-policy.mjs) | 工具 |  |

## test/integration/tools/setup

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [setup-profile-fixture.mjs](../../../test/integration/tools/setup/setup-profile-fixture.mjs) | 工具 |  |
| [verify-early-windows-setup.mjs](../../../test/integration/tools/setup/verify-early-windows-setup.mjs) | 工具 |  |
| [verify-setup-artwork.mjs](../../../test/integration/tools/setup/verify-setup-artwork.mjs) | 工具 |  |
| [verify-setup-profile.mjs](../../../test/integration/tools/setup/verify-setup-profile.mjs) | 工具 |  |
| [verify-setup-workflow.mjs](../../../test/integration/tools/setup/verify-setup-workflow.mjs) | 工具 |  |
| [verify-win95-installed-profile.mjs](../../../test/integration/tools/setup/verify-win95-installed-profile.mjs) | 大增量 |  |
| [verify-win95-launch-profiles.mjs](../../../test/integration/tools/setup/verify-win95-launch-profiles.mjs) | 大增量 |  |
| [verify-win95-setup-media.mjs](../../../test/integration/tools/setup/verify-win95-setup-media.mjs) | 专项 |  |
| [verify-win95-setup-profile.mjs](../../../test/integration/tools/setup/verify-win95-setup-profile.mjs) | 大增量 |  |
| [win95-setup-fixture.mjs](../../../test/integration/tools/setup/win95-setup-fixture.mjs) | 工具 |  |

## test/integration/tools/win-path

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [verify-relocation.mjs](../../../test/integration/tools/win-path/verify-relocation.mjs) | 拆分 | 是 |
| [verify-win95-relocation.mjs](../../../test/integration/tools/win-path/verify-win95-relocation.mjs) | 大增量 |  |

## test/integration/vdmboot

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [dos-family.mjs](../../../test/integration/vdmboot/dos-family.mjs) | 配套 |  |
| [lfn-pair.mjs](../../../test/integration/vdmboot/lfn-pair.mjs) | 配套 |  |
| [observe-setup101.mjs](../../../test/integration/vdmboot/observe-setup101.mjs) | 专项 |  |
| [policy.mjs](../../../test/integration/vdmboot/policy.mjs) | 配套 |  |
| [verify-directory-boot.mjs](../../../test/integration/vdmboot/verify-directory-boot.mjs) | 中候选 |  |
| [verify-media.mjs](../../../test/integration/vdmboot/verify-media.mjs) | 拆分 |  |
| [verify-pe-return.mjs](../../../test/integration/vdmboot/verify-pe-return.mjs) | 中候选 |  |
| [verify-win3.mjs](../../../test/integration/vdmboot/verify-win3.mjs) | 中候选 |  |
| [w30.mjs](../../../test/integration/vdmboot/w30.mjs) | 配套 |  |
| [w31.mjs](../../../test/integration/vdmboot/w31.mjs) | 配套 |  |
| [w32.mjs](../../../test/integration/vdmboot/w32.mjs) | 配套 |  |
| [win3-desktop.mjs](../../../test/integration/vdmboot/win3-desktop.mjs) | 配套 |  |
| [win31-install.mjs](../../../test/integration/vdmboot/win31-install.mjs) | 专项 |  |
| [win9x-install.mjs](../../../test/integration/vdmboot/win9x-install.mjs) | 专项 |  |

## test/integration

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [verify-application-search.mjs](../../../test/integration/verify-application-search.mjs) | 中候选 |  |
| [verify-broker-io-handoff.mjs](../../../test/integration/verify-broker-io-handoff.mjs) | 中候选 | 是 |
| [verify-broker-retirement.mjs](../../../test/integration/verify-broker-retirement.mjs) | 中候选 | 是 |
| [verify-chain-input-driver.mjs](../../../test/integration/verify-chain-input-driver.mjs) | 对账 |  |
| [verify-command-native-edit-return.mjs](../../../test/integration/verify-command-native-edit-return.mjs) | 中候选 | 是 |
| [verify-command-observation.mjs](../../../test/integration/verify-command-observation.mjs) | 中候选 |  |
| [verify-component-fixtures.mjs](../../../test/integration/verify-component-fixtures.mjs) | 拆分 | 是 |
| [verify-console-caf-return.mjs](../../../test/integration/verify-console-caf-return.mjs) | 中候选 |  |
| [verify-console-source-handoff.mjs](../../../test/integration/verify-console-source-handoff.mjs) | 中候选 |  |
| [verify-continuous-worker-chain.mjs](../../../test/integration/verify-continuous-worker-chain.mjs) | 中候选 |  |
| [verify-cpu-guest-programs.mjs](../../../test/integration/verify-cpu-guest-programs.mjs) | 中候选 |  |
| [verify-dem-fcb-guest.mjs](../../../test/integration/verify-dem-fcb-guest.mjs) | 中候选 |  |
| [verify-direct-task-trace.mjs](../../../test/integration/verify-direct-task-trace.mjs) | 中候选 |  |
| [verify-dlc-provider-boundary.mjs](../../../test/integration/verify-dlc-provider-boundary.mjs) | 中候选 |  |
| [verify-dos-command-continuation.mjs](../../../test/integration/verify-dos-command-continuation.mjs) | 中候选 |  |
| [verify-dos-device-media.mjs](../../../test/integration/verify-dos-device-media.mjs) | 中候选 |  |
| [verify-dos-frame-publication.mjs](../../../test/integration/verify-dos-frame-publication.mjs) | 中候选 |  |
| [verify-dos-guest-state.mjs](../../../test/integration/verify-dos-guest-state.mjs) | 拆分 | 是 |
| [verify-dos-native-loss.mjs](../../../test/integration/verify-dos-native-loss.mjs) | 中候选 | 是 |
| [verify-dos-observation.mjs](../../../test/integration/verify-dos-observation.mjs) | 中候选 |  |
| [verify-dos-wow-isolation.mjs](../../../test/integration/verify-dos-wow-isolation.mjs) | 中候选 |  |
| [verify-dos4gw-nesticle.mjs](../../../test/integration/verify-dos4gw-nesticle.mjs) | 中候选 | 是 |
| [verify-dpmi-prebuilt-cleanup.mjs](../../../test/integration/verify-dpmi-prebuilt-cleanup.mjs) | 中候选 |  |
| [verify-forcedos.mjs](../../../test/integration/verify-forcedos.mjs) | 中候选 |  |
| [verify-frontend-lifetime.mjs](../../../test/integration/verify-frontend-lifetime.mjs) | 中候选 |  |
| [verify-frontend-relaunch.mjs](../../../test/integration/verify-frontend-relaunch.mjs) | 中候选 | 是 |
| [verify-frontend-restoration.mjs](../../../test/integration/verify-frontend-restoration.mjs) | 中候选 |  |
| [verify-frontend-transport-contracts.mjs](../../../test/integration/verify-frontend-transport-contracts.mjs) | 拆分 | 是 |
| [verify-guest-audio-output.mjs](../../../test/integration/verify-guest-audio-output.mjs) | 中候选 | 是 |
| [verify-guest-desktop-startup.mjs](../../../test/integration/verify-guest-desktop-startup.mjs) | 拆分 | 是 |
| [verify-guest-lfn.mjs](../../../test/integration/verify-guest-lfn.mjs) | 中候选 | 是 |
| [verify-guest-windows-audio.mjs](../../../test/integration/verify-guest-windows-audio.mjs) | 拆分 | 是 |
| [verify-memory-transition-guest.mjs](../../../test/integration/verify-memory-transition-guest.mjs) | 中候选 |  |
| [verify-missing-hook-dll.mjs](../../../test/integration/verify-missing-hook-dll.mjs) | 中候选 |  |
| [verify-mixed-batch.mjs](../../../test/integration/verify-mixed-batch.mjs) | 拆分 | 是 |
| [verify-monitor-tree-integration.mjs](../../../test/integration/verify-monitor-tree-integration.mjs) | 中候选 |  |
| [verify-native-console-close.mjs](../../../test/integration/verify-native-console-close.mjs) | 中候选 |  |
| [verify-native-console-routing.mjs](../../../test/integration/verify-native-console-routing.mjs) | 中候选 |  |
| [verify-native-guest-output.mjs](../../../test/integration/verify-native-guest-output.mjs) | 中候选 |  |
| [verify-native-gui-routing.mjs](../../../test/integration/verify-native-gui-routing.mjs) | 中候选 | 是 |
| [verify-native-hook-chain.mjs](../../../test/integration/verify-native-hook-chain.mjs) | 中候选 |  |
| [verify-native-machine-projection.mjs](../../../test/integration/verify-native-machine-projection.mjs) | 中候选 |  |
| [verify-native-modal-control.mjs](../../../test/integration/verify-native-modal-control.mjs) | 中候选 |  |
| [verify-native-monitor.mjs](../../../test/integration/verify-native-monitor.mjs) | 中候选 | 是 |
| [verify-native-observation.mjs](../../../test/integration/verify-native-observation.mjs) | 中候选 |  |
| [verify-native-vt-fidelity.mjs](../../../test/integration/verify-native-vt-fidelity.mjs) | 中候选 |  |
| [verify-nested-broker-lifecycle.mjs](../../../test/integration/verify-nested-broker-lifecycle.mjs) | 中候选 |  |
| [verify-ntvdm-export-live.mjs](../../../test/integration/verify-ntvdm-export-live.mjs) | 中候选 | 是 |
| [verify-ntvwm-carrier.mjs](../../../test/integration/verify-ntvwm-carrier.mjs) | 中候选 |  |
| [verify-ntvwm-session-management.mjs](../../../test/integration/verify-ntvwm-session-management.mjs) | 中候选 | 是 |
| [verify-original-dos-programs.mjs](../../../test/integration/verify-original-dos-programs.mjs) | 拆分 | 是 |
| [verify-pic-reset-eoi.mjs](../../../test/integration/verify-pic-reset-eoi.mjs) | 中候选 |  |
| [verify-redirector-guest.mjs](../../../test/integration/verify-redirector-guest.mjs) | 拆分 | 是 |
| [verify-root-carrier-exit.mjs](../../../test/integration/verify-root-carrier-exit.mjs) | 中候选 |  |
| [verify-run16-dos-control.mjs](../../../test/integration/verify-run16-dos-control.mjs) | 中候选 |  |
| [verify-run16-service-loss.mjs](../../../test/integration/verify-run16-service-loss.mjs) | 中候选 |  |
| [verify-s44-vdd-shadow.mjs](../../../test/integration/verify-s44-vdd-shadow.mjs) | 中候选 |  |
| [verify-s7-rpc-fixtures.mjs](../../../test/integration/verify-s7-rpc-fixtures.mjs) | 拆分 | 是 |
| [verify-sftcon.mjs](../../../test/integration/verify-sftcon.mjs) | 拆分 | 是 |
| [verify-shadow-readers.mjs](../../../test/integration/verify-shadow-readers.mjs) | 中候选 |  |
| [verify-shared-kvm.mjs](../../../test/integration/verify-shared-kvm.mjs) | 对账 | 是 |
| [verify-startup-audio.mjs](../../../test/integration/verify-startup-audio.mjs) | 大增量 | 是 |
| [verify-text-geometry-handoff.mjs](../../../test/integration/verify-text-geometry-handoff.mjs) | 中候选 |  |
| [verify-twelve-target-chain.mjs](../../../test/integration/verify-twelve-target-chain.mjs) | 中候选 |  |
| [verify-video-frame-delivery.mjs](../../../test/integration/verify-video-frame-delivery.mjs) | 中候选 |  |
| [verify-video7-mode-flags.mjs](../../../test/integration/verify-video7-mode-flags.mjs) | 中候选 |  |
| [verify-win101-mouse-driver-guest.mjs](../../../test/integration/verify-win101-mouse-driver-guest.mjs) | 中候选 |  |
| [verify-win16-boundary-probes.mjs](../../../test/integration/verify-win16-boundary-probes.mjs) | 中候选 |  |
| [verify-win16-ddeml-probe.mjs](../../../test/integration/verify-win16-ddeml-probe.mjs) | 中候选 | 是 |
| [verify-win16-directory-probe.mjs](../../../test/integration/verify-win16-directory-probe.mjs) | 中候选 |  |
| [verify-win16-guest-contracts.mjs](../../../test/integration/verify-win16-guest-contracts.mjs) | 中候选 |  |
| [verify-win16-message-probe.mjs](../../../test/integration/verify-win16-message-probe.mjs) | 中候选 | 是 |
| [verify-win16-multimedia-timer-probe.mjs](../../../test/integration/verify-win16-multimedia-timer-probe.mjs) | 中候选 | 是 |
| [verify-win16-native-launch.mjs](../../../test/integration/verify-win16-native-launch.mjs) | 中候选 | 是 |
| [verify-win16-printdlg.mjs](../../../test/integration/verify-win16-printdlg.mjs) | 专项 |  |
| [verify-win16-service-probes.mjs](../../../test/integration/verify-win16-service-probes.mjs) | 中候选 |  |
| [verify-win16-shell-hook-probe.mjs](../../../test/integration/verify-win16-shell-hook-probe.mjs) | 中候选 | 是 |
| [verify-win31-groups.mjs](../../../test/integration/verify-win31-groups.mjs) | 中候选 |  |
| [verify-win31-mouse-mocks.mjs](../../../test/integration/verify-win31-mouse-mocks.mjs) | 中候选 |  |
| [verify-win31-patinvert.mjs](../../../test/integration/verify-win31-patinvert.mjs) | 中候选 |  |
| [verify-win95-bootlogo.mjs](../../../test/integration/verify-win95-bootlogo.mjs) | 大增量 |  |
| [verify-win95-loader.mjs](../../../test/integration/verify-win95-loader.mjs) | 专项 |  |
| [verify-win95-rmm.mjs](../../../test/integration/verify-win95-rmm.mjs) | 大增量 |  |
| [verify-window-mouse.mjs](../../../test/integration/verify-window-mouse.mjs) | 中候选 |  |
| [verify-wow-app-interaction.mjs](../../../test/integration/verify-wow-app-interaction.mjs) | 中候选 |  |
| [verify-wow-clipboard-transfer.mjs](../../../test/integration/verify-wow-clipboard-transfer.mjs) | 专项 |  |
| [verify-wow-diagnostic-cost.mjs](../../../test/integration/verify-wow-diagnostic-cost.mjs) | 专项 |  |
| [verify-wow-edit-tabstop-guest.mjs](../../../test/integration/verify-wow-edit-tabstop-guest.mjs) | 中候选 |  |
| [verify-wow-external-native.mjs](../../../test/integration/verify-wow-external-native.mjs) | 中候选 | 是 |
| [verify-wow-guest-api.mjs](../../../test/integration/verify-wow-guest-api.mjs) | 中候选 | 是 |
| [verify-wow-host-attach-failure.mjs](../../../test/integration/verify-wow-host-attach-failure.mjs) | 中候选 |  |
| [verify-wow-idle-shared.mjs](../../../test/integration/verify-wow-idle-shared.mjs) | 中候选 |  |
| [verify-wow-logon-gameplay.mjs](../../../test/integration/verify-wow-logon-gameplay.mjs) | 专项 |  |
| [verify-wow-mine-gameplay.mjs](../../../test/integration/verify-wow-mine-gameplay.mjs) | 中候选 | 是 |
| [verify-wow-mine-latency.mjs](../../../test/integration/verify-wow-mine-latency.mjs) | 专项 |  |
| [verify-wow-observer-cost.mjs](../../../test/integration/verify-wow-observer-cost.mjs) | 专项 |  |
| [verify-wow-output-contracts.mjs](../../../test/integration/verify-wow-output-contracts.mjs) | 中候选 |  |
| [verify-wow-paired-callback-cost.mjs](../../../test/integration/verify-wow-paired-callback-cost.mjs) | 专项 |  |
| [verify-wow-paired-latency.mjs](../../../test/integration/verify-wow-paired-latency.mjs) | 专项 |  |
| [verify-wow-sol-options.mjs](../../../test/integration/verify-wow-sol-options.mjs) | 中候选 | 是 |
| [verify-wow-write-lifecycle.mjs](../../../test/integration/verify-wow-write-lifecycle.mjs) | 中候选 |  |
| [verify-xms-block-guest.mjs](../../../test/integration/verify-xms-block-guest.mjs) | 中候选 |  |

## test/integration/wow-performance

| 文件 | 初步处置 | 直引 |
| --- | --- | --- |
| [build.cmd](../../../test/integration/wow-performance/build.cmd) | 配套 |  |
| [pixel-cost.mjs](../../../test/integration/wow-performance/pixel-cost.mjs) | 专项 |  |
| [verify.mjs](../../../test/integration/wow-performance/verify.mjs) | 专项 |  |
