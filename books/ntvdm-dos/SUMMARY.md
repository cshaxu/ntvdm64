# Summary

* [About this book](README.md)
* [Method, evidence, and current status](method-and-status.md)
* [Evidence model and minimum-diff rules](evidence-model.md)
* [Glossary](glossary.md)

## Part 1 — Source, Build, and Startup

* [1.1 Source perimeter and build identity](part-1/1.1-source-perimeter.md)
* [Historical CCPU execution research](part-1/ccpu-software-execution-research.md)
* [OpenNT MVDM source architecture (Chinese)](part-1/opennt-mvdm-source-architecture-zh.md)
* [1.2 DOS session creation and startup configuration](part-1/1.2-session-configuration.md)
* [1.3 DOS image load and initial handoff](part-1/1.3-image-handoff.md)

## Part 2 — Execution and Lifecycle

* [2.1 DOS/host call ABI](part-2/2.1-dos-host-abi.md)
* [2.2 EXEC and parent/child return](part-2/2.2-exec-parent-return.md)
* [Multitask frontend and task chains (Chinese)](part-2/multitask-frontend-task-chains-zh.md)
* [2.3 Exit, cancellation, and session retirement](part-2/2.3-exit-retirement.md)

## Part 3 — File and Path Services

* [3.1 Drives, directories, and paths](part-3/3.1-drive-path.md)
* [3.2 File handles and read/write](part-3/3.2-file-handles.md)
* [3.3 Search, FCB, and metadata](part-3/3.3-search-fcb-metadata.md)
* [3.4 Volumes, disks, and IOCTL](part-3/3.4-volume-disk-ioctl.md)

## Part 4 — DOS Addressing and Extended Memory

* [4.1 Conventional memory, UMB, and A20](part-4/4.1-address-umb-a20.md)
* [4.2 XMS, EMS, and mappings](part-4/4.2-xms-ems-mapping.md)
* [4.3 DOS extender and DPMI host](part-4/4.3-dpmi-host.md)

## Part 5 — Console and Interaction

* [5.1 Text, screen, and console state](part-5/5.1-console-text.md)
* [Guest VxD and internal frontend bridge (Chinese)](part-5/multitask-guest-vxd-bridge-zh.md)
* [5.2 Keyboard, mouse, and input events](part-5/5.2-input-events.md)
* [5.3 Graphics display and host presentation](part-5/5.3-graphics-presentation.md)

## Part 6 — Devices and Timing

* [6.1 Timing and interrupt delivery](part-6/6.1-timing-interrupt.md)
* [6.2 Serial, parallel, and printing](part-6/6.2-serial-parallel-printing.md)
* [6.3 Sound, removable media, and VDD](part-6/6.3-sound-removable-vdd.md)

## Part 7 — Network and System Services

* [7.1 Network files and redirector](part-7/7.1-network-files.md)
* [7.2 Network sessions and identity](part-7/7.2-network-sessions.md)
* [7.3 Errors, localization, and diagnostics](part-7/7.3-errors-localization-diagnostics.md)

## Part 8 — Modern Connection and Acceptance

* [8.1 Public APIs and required compatibility services](part-8/8.1-public-api-compatibility.md)
* [8.2 Minimum diff and implementation validation](part-8/8.2-minimum-diff-validation.md)
