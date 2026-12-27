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
