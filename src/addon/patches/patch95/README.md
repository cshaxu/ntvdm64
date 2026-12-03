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

## Supported operation

`patch95.exe prepare INPUT-VMM32 OUTPUT-VMM32` is the only operation.
SETVER and KRNL NE-header processing were already removed; RMM preparation
and restoration are now removed too. All retired commands return 64 without
writing output. KRNLEXEC.SYS handles kernel execution classification, and
rmmcmp95.386 supports original RMM.PDR without rewriting it.

The regression test is `test/integration/patch95_identity_test.ps1`.
It checks unchanged VMM preparation, idempotence and input rejection, and
rejection of all retired commands. Historical RMM binding evidence remains
historical; its old command-line operations are no longer available.
