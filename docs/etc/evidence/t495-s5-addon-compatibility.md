# T495 S5 P6 Win95/Win98 addon compatibility

The owner requested delivery of the verified addon repairs before continuing
Win98 installation research. S5 remains open. This batch changes no host
component, XP mirror, original guest binary or user installation.
Non-error mirror delta: zero points, zero lines.

| Component | Repair and evidence |
| --- | --- |
| IOSCMP95.386 | Recognize the original IOS registration/query sequence and derive its cache-store address, replacing Win95-only handler/cache offsets. Validate pages, alignment and signatures before one-time publication. Original instructions and service chaining remain intact. Win95/Win98 layout and rejection fixtures pass. |
| LFNCMP95.DLL | Treat access as bits0-2, bit3 as random access, bit15 as sequential access, and bit12 as extended size. Send cache hints to the native file API and strip those three non-access flags before association with the original DOS handle. Existing DOS ownership and rollback remain unchanged. |
| LFNCMP95.386 | Adapt protected-mode DOS6900's 25-byte volume record through the existing serialized low-memory buffer. Retain selector/offset width, page validation, original DOS lookup, client-state restoration and error reporting. AX6901 still chains. |
| PDBCMP95.386 | Locate the same original VWIN32 cache initialization within the observed 17-byte displacement range. Check the original CurrentPDB value before adjustment. Both observed layouts pass; malformed/out-of-range stores remain unchanged. |

## Confirmed failure and bounded fix

Read-only r138 records show Win32 DS167 base0 and EDX0063F20A entering
VWIN32 Int21Dispatch (002A0010). The V86 path retained EDX but set DS0;
original NTDOS/DEM consumed DS:DX and wrote volume information at low linear
F20A. Before/after r135 snapshots identify original KRNL386 code replaced by
serial2835E92F, label code, and filesystem NTFS. An accidental E9 displacement
then caused a later invalid instruction path. This is not proof of bad CPU
jump arithmetic or failed ordinary demand paging.

The addon boundary now converts the buffer before original DOS execution.
r139 records output at CB12:0000 and reaches Setup's control-panel and Start
Menu installation, beyond the former overwrite. It has not completed setup
or reached the installed desktop. Later repeated execution at FE2E:4520 is
SVC_DEMIOCTL and remains the next investigation point.

## Verification and publication

The [machine-readable receipt](t495-s5-addon-compatibility.json) retains final
image identities, failure-before results, timings and actual Win95 results.

- Final addon units: 26/26 groups; 36.204 seconds including cached build.
- New volume/PDB tests fail against the HEAD baseline and pass after repair.
  Volume cases cover 32/16-bit offsets, cross-page buffers, DOS errors, invalid
  descriptors/pages/info levels, balanced locks and unchanged guard bytes.
- Actual published LFNCMP95.DLL passed native registration/dispatch and file
  ownership/rollback tests.
- Final published addons passed one isolated real Win95 start with desktop,
  RMM/IOS/PDB/INSIGNIA witnesses, long-name read/write, real volume query, WAV
  and MIDI, DOS window/fullscreen roundtrip and accepted exit1. PDB readiness
  is63 with zero faults; IOS publishes once with intact guards. LFN reports
  two successful requests and volume serial2835E92F. Exit1 remains the existing
  approved boundary; it is not reported as exit0.
- All thirteen host inputs match the current released package. Addons were
  published only through tools/publish-addons.cmd to assets/release. No addon
  was copied into O:/WINNT.

One initial test invocation used O:/WINNT directly, which the test stage
rejects because it requires a build-owned input. It did not start guest. The
retry used a build-owned package verified against all thirteen release hashes.
An initial unit runner rejected the expanded PASS description; its expected
marker was synchronized and the entire addon suite rerun. Neither failure is
reported as a product pass or discarded from the local evidence.

Host memory/timer candidates and the experiment globally advertising DOS7.10
are excluded. The latter still needs a configuration boundary preserving the
Win95 default. Full host regression was not run for this addon-only batch.
Original Windows files were neither modified nor recompiled.
