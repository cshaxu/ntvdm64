# T495 S1 SPC486 source restoration and build receipt

The owner limited S1 to original branch restoration and a successful SPC486
build. Main began at `23c9807b2`. The recovery input was local XP SP1 Git object
`a2f6d7c93aa4f11efc51147566d5961c59a8ef89`, under
`Source/XPSP1/NT/base/mvdm`.

Restored 35 marked branch bodies in 15 CCPU and BIOS files under
`src/mvdm-host/softpc.new`. The affected groups are instruction decode and
execution, read-modify-write, stack fault information, segment and paging
rules, CPU reset and FPU error handling, and a BIOS service branch. The
unselected PIG comparison path remains under its existing exclusion. The
restoration keeps the current surrounding adaptations.

`tools\build.cmd x86 spc486` exited 0 with MSVC x86 19.43.34809.0.
The generated `c_main.c` compiler command had both `/DSPC386` and
`/DSPC486`. The worker and WOW32 linked in the independent
`build/.ninja/msvc-x86-spc486-release-ccache` tree.

| Output | SHA-256 |
| --- | --- |
| `worker/ntvdm.exe` | `0f123f42c04af5ebf8638d358084a14af948f4f80df4a6e8546e1dd72c824b0b` |
| `wow32/wow32.dll` | `ec8ed246d807045f58710c3d2758b5118b8b7ab52c0af259af24a0e87060d23d` |

The default presets set `SPC486=OFF` and keep their existing
`/DSPC386` definitions. S1 performed no runtime tests or publication.
The existing unit suite begins the runtime qualification in S2.
