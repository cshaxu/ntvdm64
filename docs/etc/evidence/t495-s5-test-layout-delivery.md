# T495 S5 P4 test layout and Full delivery

Unit tests follow their owning source or tool directories. Shared unit support
lives under test/support, and integration preparation, observations, and tool
integration tests live under test/integration. Addon paths, build recipes,
and release provenance were reconciled in the same delivery.

Full exposed stale guest-probe paths, a comparison between unstamped cache
inputs and stamped runtime images, and hard-coded FAT16 geometry in the DOS
and Win95 FATADD witnesses. Both witnesses now derive the tested volume
layout from the BPB and check actual file contents.

Cached default x86/x64, SPC486 x86, and addon builds passed. The SPC486 host
package 6A7A8CC5-8844-40BA-9614-47D1CEA60923 was published
to assets/release and O:/WINNT/system32 before testing. All 26 host image
hashes match. Publication manifest SHA-256 is 8A4082F142AAF4BE6465A6F0BADF6F91880DBC1B929FFC58931F644B311A24E6.
All 23 addon image hashes match their repository release manifest.

The isolated test copy uses the approved original winnt.zip files and the
same published host images. The live guest directory was reconciled from
that archive for EGA.CPI, CTL3DV2.DLL, LANMAN.DRV, NETAPI.DLL, and SETVER.EXE.
The package and the live guest directory each passed 69 identity checks.
Existing live configuration was preserved. The tracked XP mirror and
guest archive are unchanged. Non-excluded mirror delta is zero points and
zero lines.

The maintained unit suite passed 601/601 in 135151 ms.
Preparation, builds, and execution recorded 9699, 89884, and 68556 ms respectively.
Full integration passed 36/36. Subsequent attempts selected failed and
unexecuted gates only. Win95 WINPATH relocation also passed on isolated
hive copies.

| Gate | Passing run | Elapsed ms |
| --- | --- | ---: |
| guest-media | full-continuation | 8324 |
| win30-enhanced | full-final | 58484 |
| win31-standard | full-continuation | 48115 |
| fatadd | full-fatadd | 106130 |
| compat95-version | full-final | 24375 |
| guest-lfn | full-fatadd | 27051 |
| guest-audio | full-continuation | 77281 |
| win31-desktop-audio | full-continuation | 83978 |
| win95-desktop-audio | full-continuation | 135116 |
| wow-native-launch | full-continuation | 23084 |
| wow-sol-options | full-continuation | 24994 |
| unit-tests | full-verified | 135404 |
| console-input-batch | full-verified | 19754 |
| ntvdm-export-ordinals | full-verified | 386 |
| wow-frontiers | full-continuation | 65122 |
| Console-17 | full-continuation | 38460 |
| Window-17 | full-continuation | 36123 |
| rpc | full-verified | 16416 |
| native-monitor | full-verified | 7085 |
| ntvdmd-live | full-verified | 17275 |
| dos-install-drivers | full-continuation | 45911 |
| dos-redirector-netapi | full-continuation | 32431 |
| dos-vdd-devices | full-continuation | 33005 |
| patch-relocation | full-continuation | 9165 |
| mixed-batch-hooks | full-continuation | 36654 |
| native-gui | full-verified | 18248 |
| version-negatives | full-verified | 1460 |
| strict-dir | full-verified | 12079 |
| modern-edit-return | full-verified | 33451 |
| cooked-return | full-verified | 40201 |
| rapid-relaunch | full-verified | 3127 |
| interactive-relaunch | full-verified | 7534 |
| session-isolation | full-verified | 8954 |
| retirement-wiring | full-verified | 27279 |
| keyb-tsr-exit | full-verified | 5847 |
| nested-window-handoff | full-verified | 5903 |
| dos4gw-nesticle | full-verified | 19342 |

Local raw logs are under build/test-layout/delivery. Win98 Setup completion
remains in the active S5 packet.
