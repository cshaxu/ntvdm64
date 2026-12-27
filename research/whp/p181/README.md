# P172â€“P181 â€” single-worker VDMBOOT qualification

Independent research only. No release or main merge. P172 checked origin/main
30a2351d7e against 1f914283de. No new rebase was required.

## P173 â€” build

Run research/whp/rebuild.cmd configure worker companions probes from the repo root.
The x64 graph now reads tools/build/worker directly. The launcher compiles the
real main.c with the opt-in NTVDM_DUAL_CPU definition. No launcher source
substitution or alternate launcher Ninja file is used. Ordinary builds retain
their command line. Use a fresh service ID per engine. Selection in this trial
is inherited at service creation, not negotiated with a running service.

VDMFAT runs inside NTVDM and must match its bitness. The same source now builds
x86 and x64 with separate outputs and matching export decorations. The same
volume contracts run against both. The original long-path test exceeded the DOS
packet limit. Only the fixture directory uses the shared short-root allocator.

Tracked MVDM and non-MVDM changes versus origin/main are zero. The worker
still uses the research projection, debug DLL glue and test trace. The audit
of actual compiler inputs found 36 hunks (-34/+40) across nine mirror samples,
10 (-17/+21) in four ABI files and 125 (-91/+125) in 34 generated VGA files.
This is not a projection-free production build.

## P174 â€” validation

tools/test.cmd small whp174d passed 1051 checks in 129.078 s. Test support 118,
CTest 284, addon 36, native host 468, SPC386 145. The checkpoint separately
reports 107 out-of-selection entries. It does not exercise the x64 engine.
The independent build passed machine, VGA planes, VdmTib layout and x64
VDMFAT volume checks for 3.30 and 6.22.

## P175 â€” DOS matrix

Set DOS330_ROOT to the original 3.30 system directory and DOS_FAMILY_ROOT to
the versioned media root used by the project. From build/p124 run
python ../../research/whp/p181/boot.py whp and repeat with ccpu40.
Run sequentially, using the dedicated WHP4C4 scratch directory.
Use only local approved inputs. No original disk is mounted writable.
Both engines use the same executable. Each case verifies the three original
system hashes before and after both boots, the engine trace and the guest
receipts. 3.30, 5.00, 6.22, 7.0 and 7.1 verify VER plus a marker written and
read on separate boots. 8.0 uses the kernel8 witness, not a COMMAND prompt.

Worker SHA256 11314384353DC7EB7E18AC165A7C3180D6B3AC156319F75E673C01EDB2F3EF19
Launcher SHA256 B602820B1F961C6B4E8BC2F01F8EB6FAD6DF1DF5BDF5000371100D498A4F70A3
VDMFAT SHA256 9755ABF3DE771BF510B8310415F948099D9A0A5D0B84FABF4157E05150B63D0A

P175 result on the above worker: 12/12 engine/version combinations passed,
24 successful boots, with no engine substitution.

## P176–P181 — Windows qualification in progress

Set PROBE_ENGINE to whp or ccpu40. Run python -B ../../research/whp/p181/win3.py
31 S drive-root from build/p124, substituting 30 or 31 and R, S or 3.
Only use a trusted research installation with DOS 6.22 and a WINDOWS directory.
The probe checks startup, Program Manager, mode bits, and a receipt written by
the returning DOS shell. This is a desktop smoke test, not an install or input test.

| DBT39 copy | Engine | Mode | GetWinFlags | HWND | DOS return |
| --- | --- | --- | --- | --- | --- |
| W30C | WHP | real | 08 | 4396 | pass |
| W30C | WHP | standard | 19 | 4396 | pass |
| W30C | WHP | enhanced | 29 | 4420 | pass |
| W31C | WHP | enhanced | 29 | 4456 | pass |
| W31C | WHP | standard | absent | absent | FF |
| W31C | CCPU40 | standard | 19 | 4456 | pass |

The WHP standard case failed twice. The instrumented second run wrote a DOS
6.22 receipt before WIN but no Win16 boot or return receipt. The WHP trace
did not record a failing platform HRESULT. FF is the initial VdmExitCode
in nt_reset.c and does not identify a cause. Trace the guest transition
and worker termination before changing execution semantics.

Next milestones: P176 early Windows startup and return, P177 resolve 3.1
standard mode and qualify 3.x input and 3.2, P178 validate 95/98/Me installation
and interaction, P179 compare application timings, P180 audit layer boundaries
and projections, P181 record the release decision. Prior installed-copy
results are not evidence for this new path.

## P176 - early Windows on NTDOS

W101 and W203 use their installed NTDOS profiles. The independent test checkout
used the pending T519 tier definitions on top of 30a2351d7e. early.patch applies
with git apply --unidiff-zero to the pending verify-early-desktop.mjs test only
(SHA256 59edd296223af996bc753d06159efd83301ed061a6ef458927b8eebc47063861).
It selects installed copies, rewrites stale drive paths in disposable copies,
and waits for Executive selection and File/Run presentation. Pixel checks
are specific to those installations.

The x64 COMMAND child returned INVALID_HANDLE (6) without HOST.OK. FETCHDWORD
zero-extended the 32-bit absent standard handles. Sign-extend all three slots
in the x64 build projection. The ten-file host projection sample now totals
39 hunks, 37 removed and 43 added lines (previous 36, 34, 40). Tracked mirror
sources did not change.

Worker F4BA96B1A6534161E7CD9E3927592C979028B89BEB15B0784699A82A1E119953
ran with WHP_EXPERIMENT_CPU=whp on private desktops. Traces added four WHP
starts and exits without CCPU fallback. Both versions wrote two PE32 records
via keyboard and mouse in normal mode and none under DOSONLY. The NE probe
recorded INIT and all observers returned zero. Executive ready times in ms
(normal / DOSONLY) were 4665 / 4674 for 1.01 and 5455 / 5714 for 2.03.
Evidence whpq101 and whpq203.

## P177 - MS-DOS 6.22 and Windows 3.x via VDMBOOT

The failed 3.1 standard run reached protected-mode stack validation with
TR selector 88h type 1, then fault 45 and double fault. CPU40 uses the busy
286 TSS type to select SS0 at byte 4 rather than byte 8. Normalize the loaded
TR type on WHP import as LTR does. Five consecutive standard boots passed.

From build/p124 run python -B ../../research/whp/p181/desktop.py VERSION
SOURCE MODE EVIDENCE. For install, SOURCE is the prepared kit and DOS622_ROOT
names the DOS source. For r, s or 3, SOURCE is the previous install's installed
directory. Use fresh evidence names. All three installations passed. On worker
C6C52A8766CB53A309D03F54596A587B86DEFB324FCB1AED3F8607842FBC412B the
seven desktop tests with input and exit receipts passed.

| Windows | Modes | GetWinFlags (decimal) | HWND |
| --- | --- | --- | --- |
| 3.0 | real, standard, enhanced | 8, 25, 41 | 4396, 4396, 4420 |
| 3.1 | standard, enhanced | 25, 2089 | 4456, 4456 |
| Chinese 3.2 | standard, enhanced | 25, 2089 | 5496, 5496 |

Both 3.1 and 3.2 enhanced runs created 2097152-byte swap files.
These are separate from the x86 Full suite and its editor and sound gates.

## T519 test checkout and scope

Local snapshot, no system deployment. The main checkout's L0-L5 selectors
were pending changes at 30a2351d7e. The x86 build uses the normal product
graph. Run tools/test.cmd L0 with an independent run name. The initial
SPC386 cold compile hit the 600 s deadline. After building the same target
list, the incremental run whp176c passed 1516 executions (38 tools, 90
support, 273 CTest, 37 addon, 353 SPC386 and 725 native host).

The delivery slot was not used. The test checkout staged the package with
stage-system32.cmd and invoked Invoke-ProductVerification.mjs with Full,
--prepare-delivery 1 --level large --only-gates L<n> --skip-unit-tests 1.
Separate evidence under current/whp176. L1a failed the cross-BAT COMMAND
errorlevel assertion. L1b used the updated upstream verify-mixed-batch.mjs
(blob 3ba6578ba03417b956af45c9a1692a5593f5a14f) with RC64 checked inside
Mixed and cross-prompt checks for CMD. L1b passed 19/19, L2a 19/19 and
L3a 2/2. L0-L2 exercise normal CPU40 and x86 WOW, not the x64 WHP worker.

L4a passed boot, modes and relocation, but all three editor controllers
wrote to Z: with LASTDRIVE=O. L5a used an O: drive selector even though
the tests created their inputs on Z:. All three native editors missed
their seed text. The separate driver provenance test also rejected the
WHP x64 MONITOR change to ntrtl.h. editors.patch is the test-only delta
to the pending T519 checkout. It enables Z: in the copies, selects drives
from the compiled paths and preserves the optional research CPU selector.
Original disk images and timeouts were unchanged. The frame check gained a DOS font width as described below.

The x64 WHP package used a manifest calculated from the actual research
files. L4 desktop cases used x64 VDMFAT and the installed VDMBOOT fixtures.
whp3b passed 30/r, 30/s and 32/s. Missing INI/GRP utilities and the absent
research package manifest blocked the remaining checks before qualification.
After staging these inputs, whp3c passed 31/s with profile-3 and DDE in
standard and enhanced modes, 31/s-vga and the full Win31 editor gate.
Win30 and Chinese Win32 editor tests both timed out. The saved contents
were aaaseedA and bbbseedB but COMMAND stopped at echo CLOSED>A.END [Y/N]?
(stall-185.bmp and stall-161.bmp). No manual response was injected.

In the separate software test checkout only, restore the pinned x86
ntrtl.h from main for the driver provenance check. This does not validate
the WHP header against the unmodified addon manifest. L4b passed 5/6.
3.0 stopped at the same COMMAND prompt and sequence 185 as WHP. Both
3.1 and Chinese 3.2 passed. This rules out a WHP-only explanation for
3.0. The discrepant 3.2 runs do not isolate the cause.

L5b passed 3/4 (relocation, 98, Me). Win95 DOS EDIT painted 4-pixel
cells. The matcher tried only 5 to 12. editors.patch also accepts width
4 for DOS, retaining the border, repeated glyph and displacement checks.
The recorded pre-input frame matched and failed as its own after-frame.
L5c (Win95 only) passed both frame pairs and wrote both strings, then
Prompt probe B reported an illegal operation (stall-190.bmp). The 480 s
observer timed out, exit 0x53504354, with no safe power-off. L5 remains
open. The 9x tier did not exercise the x64 WHP worker.

## P182-P184 - EXEC stack and window restoration

P182 tested the pending T519 VDMBOOT source (init.inc blob b826f86b31)
in isolation. Previous tests picked up the older 212DCD91 release binary.
The same source is included on this branch. Rebuild companions assembles
build/p181/VDMBOOT.COM from this checkout, not assets/release. Its SHA256
97FDADCD1CF774068DA6177FBB7DD6766F9E50A17C513D9F315DF207638C2644
matches the candidate used in the editor tests.

The V86 EXEC bridge previously reserved the 124-byte command, handles and
return trampoline on COMMAND's own stack. DOS now allocates 64 paragraphs
per outstanding V86 call and frees them after restoring SS:SP. Real mode
keeps its existing UMB stack. With only the boot file changed, Windows 3.0
completed the same dual editor case with no command confirmation. This
isolates the changed stack path, not the exact byte overwritten. Both 3.1
and 3.2 hit an earlier full2 failure. The first graphics frame did not
prove that WINOLDAP had repainted the DOS editor.

P183 uses the same pending T519 tests as P177, applying repaint.patch
after editors.patch with git apply --unidiff-zero. Both 3.x editors use
size_editor. Require the second editor's glyphs and border at that shared
client origin before issuing the second Alt+Enter. The original frame
deadline and all input, save, readback and exit assertions remain. No
guest confirmation was supplied. Captures under current/whp176/p183.

| WHP | Repaint samples | Flags | Observer exit |
| --- | ---: | ---: | ---: |
| 30 | 37 | 41 | 0 |
| 31 | 18 | 2089 | 0 |
| 32 | 18 | 2089 | 0 |

On 3.2 the first restored sample still had an incomplete top half.
The successful sample was 3356 ms later. The three P183 tests increased
the cumulative WHP engine count from 16 to 19 without a CCPU entry.
Previous L1a-L5b directories archived under build/p181/archived after
per-file SHA256 checks, with the original L5c failure retained.

Win95 x86 software, p182soft, same boot file: both edits succeeded, but
Prompt probe B reported an invalid instruction at FFFF:0032 during exit.
The diagnostic Alt+D after failure only opened Details. The observer
timed out with no safe power-off. This is separate from the 3.x failure.

Win95 x64 WHP (P184) used the same COM and the x64 VDMFAT, W9XLFN and
W9XTIMER DLLs. The trace gained its twentieth WHP entry. Both edited files
had the expected contents and LFS.DON existed. While waiting for safe
power-off the guest displayed fatal exception 0E at 0028:C0005E76,
VMM(01)+00004E76. The saved frame is build/p181/p184fault.bmp.
The observer expired with 0x53504354. No faulting data address or common
cause with FFFF:0032 has been established. Do not count L5 as passed.
