# Win95 offline patch utility

This directory produces the AMD64 offline patch95.exe for the
owner-approved recoverable-installed-tree workflow. The binary is not loaded
by Run16, NTSRV, NTVDM, NTVWM or a guest.

- `patch95.c` validates the exact expanded VMM32 input identity, applies only
  the byte ranges in `deltas.h`, validates the exact patched identity, and
  writes a fresh output file. Already-patched VMM inputs produce the same
  output and unknown inputs are rejected. SETVER preparation is retired:
  win95-launch configures a private XP original with SETVER's own commands.
  Its DS decompressor is a bounded adaptation of
  `JHRobotics/patcher9x` `pe/ds_decompress.c` revision
  `b6e30d4b5a396dcd453b6c8e6733fd5b5cbce59e`, under the retained MIT notice
  `DS-LICENSE.txt`.
`tools/build-addon.cmd patch95` compiles it with the local MSVC Build Tools
in `/W4 /WX /MT` mode. `BUILD.CMD` delegates to the same producer and can
copy its output to a caller-specified path. Installation and rollback ownership
resides in `tools/win95-launch` and `tools/win95-path`.

The separate src/addon/patches/path95 component produces path95.exe for path repair.

## RMM compatibility binding

`prepare-rmm INPUT OUTPUT` and `restore-rmm INPUT OUTPUT` require fresh output
paths. The registered RMM.PDR is 13221 bytes, SHA256
`209F29406247807C4193BFC443661A003B69F9391C11BB0B4E4F8A60AEFBE2B0`.
Two ranges change: file offsets 0x2686 (2 bytes) and 0x26A9 (15 bytes).
The first calls compat95's private E79C query instead of DOS AX=0803; the
second removes the separate DOS AH=52 query because E79C returns both views.
The bound hash is
`B5D9CA8174402F3E53177FDB714A0069C26400DCAEE7975C6B9952B17474517B`.
LE fixups, object sizes and all other bytes remain original. This bound image
requires the paired compat95 provider; it is not a standalone DOS7 update.
Neither Microsoft binary is committed here. The file regression is
`test/integration/verify-win95-rmm-binding.ps1`; runtime acceptance is separate.

The former prepare-kernel command is retired. KRNLEXEC.SYS provides DOS
execution classification without changing KRNL386.EXE.
