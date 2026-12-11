# T495 S10: default SPC486 and dual-profile CPU units

## Delivered scope

Baseline93a99b525. The owner requested SPC486 as the default build and all
maintained SoftPC/CCPU CPU units under both profiles in every delivery size.
Root/worker CMake and ordinary/cached presets now select486. Explicit386 uses
a separate persistent cache. The prior explicit486 preset remains supported.
SPC386 remains the base platform macro; SPC486 adds the original extensions.
No host/addon implementation or original mirror was changed; non-error mirror
delta0 points/0 lines. The published13-image host package is
B19F8871-AC65-40FA-BA03-AA3F4458D875.

The common checkpoint keeps its complete selected-profile suite, then runs
CTest plus maintained native/host-object SoftPC units under the other CPU.
Either lane failing or missing fails the checkpoint. Actual original c_main
compile flags and separate worker roots are checked; negative tests reject
opposite/missing CPU definitions. Profile-independent fixtures remain marked
as such. Selection covers SoftPC providers/memory as well as CPU opcode cases.

## Build, units and publication

[Checkpoint](t495-s10-default-cpu/checkpoint.json):864/864 passed. Default486
has610 executions (34 support,170 CTest,33 addon,103 native,270 host objects);
the386 supplement has254 (170 CTest,11 native,73 SoftPC/CCPU host objects).
Preparation21.899s, aggregate cached build438.125s, execution115.540s,
wall-clock527.377s with addon/host overlap. First386 configuration built its
worker/WOW32 dependencies; persistent caches are retained for later runs.

[Default build](t495-s10-default-cpu/build-default.json) and subsequent cached
x64 build succeed. The owner authorized immediate runtime replacement after
unit verification. [Publication](t495-s10-default-cpu/publication.json) records
all26 hashes/UUIDs matching assets/release and the shared runtime. Hashes were
checked again after final tests. Host source/build inputs stayed frozen; unit
results were not attributed to a different source implementation.

## Full integration result

[Combined receipt](t495-s10-default-cpu/full-result.json) passes36/36 on the
identical final13-image package across initial Full and targeted continuations.
It is not one uninterrupted all-pass run. Failed attempts remain in that
receipt. Passing gates were reused only with unchanged relevant product inputs.
The last gate uses the owner's corrected original Win95 MIDI configuration.

Two fixture defects were fixed: NTMON previously captured a partial tree before
the required WIN64 row; it now waits for that row. Guest-copy preparation
previously compared a guest AUTOEXEC root against a physical host root; it now
compares the registered guest root. Both retain their original acceptance
conditions and pass runtime controls.

## MIDI cause and original installation configuration

The first attempts using the owner's Win95 installation failed default-MIDI
endpoint validation or exited255 before completing MCI. An active console
retry completed desktop/fullscreen/WAV/exit1 and all8 MIDI MCI calls but still
failed the500/1000Hz endpoint check. RDP availability alone was not a fix.
The prior committed host package also showed early exit255; all13 old/new
.text sections were identical. The cause of those earlier exits remains
unestablished; they are not retroactively counted as successful tests.

[Read-only registry evidence](t495-s10-default-cpu/midi-registry-readonly.json)
shows CurrentInstrument=msopl.drv<0000>, UseScheme=0 and AutoScheme=1. The
original FM path in nt_sbfm.c needs either a host MOD_FMSYNTH device or the
AdLib NtVdmControl service; compat/vdm_control.c returns STATUS_NOT_IMPLEMENTED.
A successful guest MCI return therefore does not prove audible FM playback.
The loopback observer measures the whole endpoint, not a process-isolated stream;
the unexpected spectrum alone does not identify which application emitted it.

[Native MIDI control](t495-s10-default-cpu/native-midi-calibration-result.json)
passes the same500/1000Hz messages and observer. [Explicit guest port0](t495-s10-default-cpu/midi-port0-result.json)
also passes with Roland MPU-401. This localizes the remaining problem to the
installed default Mapper selection, rather than the native MIDI synth/observer
or the working MPU path.

The owner explicitly requested configuring the original installation and
removing all temporary copies. The [final readback](t495-s10-default-cpu/original-midi-final.json)
records only three USER.DAT settings: CurrentInstrument selects MPU-401,
UseScheme=1 activates the existing default scheme routing all16 channels to
that device, and AutoScheme=0 disables automatic selection. SYSTEM.DAT and
original file attributes are unchanged. Changing CurrentInstrument alone was
insufficient; that failed attempt is preserved. No guest binary was patched.

[Final default-Mapper test](t495-s10-default-cpu/audio-mapper-scheme-result.json)
passes WAV and MIDI with port=-1,8 MCI calls each, two open/play/close rounds,
actual500/1000Hz endpoint detection, desktop/fullscreen return, driver/LFN
witnesses and natural exit1. [After-boot readback](t495-s10-default-cpu/midi-mapper-after-boot.json)
confirms the selected scheme persists. The earlier owner waiver is unnecessary
for this final36/36 result. Unimplemented FM synthesis remains a separate
capability boundary, not silently enabled by this configuration fix.

## Cleanup and closure

The mistakenly retained installation copy was removed after checking1120 files
against the source/pre-change USER.DAT: [receipt](t495-s10-default-cpu/midi-copy-cleanup.json).
All test-owned processes are joined before remaining task-local output cleanup;
necessary receipts are retained and persistent build caches remain. The shared
drive mapping and original media are unchanged. The user's separate Win98 logo
concern was traced to the shared C mapping pointing at drivec95; deployed
Windows98 artwork was correct and no mapping was changed.

S10 closes after scoped commit/push. T495 remains open.
