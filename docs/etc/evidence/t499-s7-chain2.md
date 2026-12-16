# T499 S7 CHAIN2 byte exits

Research checkpoint on 2992a3131, XP SP1 a2f6d7c93, read-only SoftPC
eace188c. [Plan](../operations/t499-mirror-reviews.md).
[Samples and identities](t499-s7-results.json). S8 remains separate.

## Recommendation

Keep the XP calls at sevid016 L21_1if_d and sevid017 L21_69if_d in
NTVDM64. Neither ran in the measured game scenes, BIOS text scroll or
Windows 3.1 desktop round trip. On SoftPC, prefer an independent
XP restoration trial for each site, retaining current binding and tail
handling. Start with mode 2 given its mixed peer CPU results. Require
peer frame and hit data before calling either restoration safe. If the
standalone guest frequently uses masked odd/even mode 0 or mode 2 and
repeated presentation times improve outside run variation, keep the
corresponding shortcut. No SoftPC binaries or sources changed here.

SoftPC T105 S2 measured cycles per odd write. Mode 0 cost 82.28 to
88.04 on 386 and 81.04 to 85.47 on 486 when restoring calls. Mode 2
changed 78.81 to 78.41 and 76.11 to 81.36. Both code placement and
the original binding matter. These numbers describe local costs only.
T106 S3 changed linear RAM copies, outside these templates.

## Matched builds

Compare the two new/cvidc templates with git diff --no-index ignoring
end-of-line whitespace. Each differs in one terminal call only. Start
from NTVDM64 worker/generated/cvidc/SEVID016.c and SEVID017.c, replacing
just the two call lines by the corresponding local goto where selected.
xx keeps both calls, gx replaces mode 0, xg replaces mode 2, gg both.
Keep 016 static and 017 automatic per P186, including CopyLocalIUH.
Keep the odd tail and SAS entry routes unchanged.

Use ninja -t commands unit_obj_cvidc_SEVID016_obj and its 017 and
tests_cvidc_vector_binding_fixture counterparts in each x86 worker
cache. Use msvc-x86.cmd with Ninja, ccache, original release includes
and flags, local source and output names. Prelink the substituted
objects with the original fixture and worker link inputs. Stage via
stage-system32.cmd -DiagnosticNtvdm in private packages. No release
or installed guest files were inputs for edits.

Inside check_chain2_rules before the group matrix, use chain2_evid
indices 0 and 2, setMarkPointers(0), zero latch and masked set/reset.
Reload r1=Gdp, r2=101h, r3=35h each iteration. Use 200000 b_write
calls per round, discard round zero, take the median of eight measured
rounds using QueryThreadCycleTime and QueryPerformanceCounter. Rotate
order xx gx gg xg four times then reverse each rotation. Each process
also passes the vector fixture including 68 BIOS CHAIN2 and 128 pixel
checks. Both profiles read 53 and 255 respectively. The tt diagnostic
sample counted 1807700 hits per target including fixture writes.

| Profile | Mode | xx | gx | xg | gg |
| --- | --- | ---: | ---: | ---: | ---: |
| 386 | 0 | 102.4 | 104.0 | 122.2 | 103.6 |
| 386 | 2 | 113.6 | 113.9 | 93.1 | 98.4 |
| 486 | 0 | 114.7 | 97.9 | 109.0 | 102.4 |
| 486 | 2 | 110.5 | 106.8 | 90.9 | 84.0 |

Cycles per call, median across eight processes. Minima and maxima
overlap. Even changing the other exit moves the median. No stable
percentage estimate. Both profiles used distinct worker caches.
The first 386 guest re-links failed before usable observation
(Win31 observer deadline, DOS 42Bh even with unchanged exits).
An older cached EXE ran. Recreating the archive alone failed. Refresh
of the 386 worker via ninja ntvdm.exe ran 29 steps including host
objects. Rebuilding the same trace archive then restored DOS startup.
Do not infer a particular stale object. 386rf results supersede the
failed 386 guest probes. Unit tests and guest observations are separate.

## Guest observations

Counters are per-process-run totals, ordered by exit 0, 016 dispatch,
exit 2, 017 dispatch, write table selections, CHAIN2 slots 0, 2, 4.
tt has only the first four. tc and rf include the ev_glue control.
Uninstrumented rows omit counters. Use the repository private desktop
observer and stageDos with fresh identities. Elapsed driver times
include staging and teardown. Use guest ticks or TIMER for drawing.

* TXT writes 4000000 bytes at B800 in BIOS mode 3. SCR scrolls the
  full screen 200 times via INT 10h/0601h. Each selected the copy
  slot four times and neither exit. See ega_writ.c basic text state.
* EGA uses mode 10h and writes 120 frames of 28000 bytes to A000.
  Mode 0 was selected once but neither exit ran. M2 explicitly sets
  GC5=12h in text mode and hit exit 2 two million times on 486.
* MIX uses mode 3 and GC8=7Fh then fresh mode 3 with GC5=12h.
  Each phase writes 2500 blocks of 4000 bytes, adding CL to AL before
  each STOSB, followed by 90 mode 10h frames. Both CPUs hit each
  target 5000000 times. Rolling readbacks start at 53, multiply by
  31 then XOR each byte into BL. Checks F785h, FD65h and E125h
  matched in both controls and all 16 uninstrumented 486 trials.
* QBASIC.EXE /RUN GOR.BAS uses a private copy of the repository
  GORILLA.BAS. Replace interactive setup and play with InitVars,
  SetScreen, the three DrawGorilla poses, RANDOMIZE 7 and five rounds
  of CLS, MakeCityScape, PlaceGorillas and DoSun. Sum POINT samples
  from (1,1) at stride 7. Both profiles reached SCREEN 9, sum 58032,
  131886 table selections and zero hits. This tests actual game
  drawing routines, excluding interactive gameplay.
* verify-guest-desktop-startup.mjs --case win31-enhanced with a private
  copy of O:/W31 and --dos-fullscreen-roundtrip 1 exercises desktop
  startup, redraw and return. Count selection separately from execution.
  386 and 486 recorded 67855 and 67747 table selections respectively,
  both with two mode 0 selections and zero hits at either exit.
  Direct completion took 18.687 and 18.813 seconds with tracing.
  These are lifecycle markers, not isolated repaint times.

## Guest timing and self-review

Four alternating 486 MIX orders (xx gx xg gg, gx gg xx xg,
xg xx gg gx, gg xg gx xx) measured BIOS ticks at 0040:006C.
One tick is about 55 ms. Other diagnostic work overlapped some runs,
so treat the following as coarse observations only.

| Segment | xx | gx | xg | gg |
| --- | ---: | ---: | ---: | ---: |
| Masked mode 0 | 29.5 | 29 | 29.5 | 29.5 |
| Mode 2 | 29.5 | 28.5 | 28 | 28 |
| Planar EGA control | 9.5 | 11.5 | 9.5 | 7.5 |

The isolated mode 0 change saved a median difference of about
27 ms across ten million writes. Mode 2 differed by about 82 ms.
Neither result establishes a user-visible gain. The unhit control
itself varied by several ticks. GOR runs follow in forward and
reverse order, with the guest's TIMER measured over five scenes.

| Variant | First seconds | Reverse seconds |
| --- | ---: | ---: |
| xx | 1.210938 | 1.210938 |
| gx | 1.152344 | 1.160156 |
| xg | 1.210938 | 1.148438 |
| gg | 1.152344 | 1.148438 |

All eight sums were 58032. The gap is about one TIMER tick and
the traced scene never executed either exit. Two trials cannot
separate clock granularity and code layout from normal variation.
No speedup attributable to the jumps. SoftPC bb82a0f8 changed sound
configuration during the work, leaving these templates identical
to eace188c.

Architectural ownership stays in generated XP rules. A jump would
avoid re-entry without removing a decision or requiring another
guard. No files moved, new production state or defensive paths.
Importing both changes would add two functional differences (+2/-4
against current templates). The two object sizes fell by 86 and 4
bytes in the experiment. The four worker images per profile have
identical lengths (2373120 bytes for 386 and 2375168 for 486).
No product changes. No Full, release, SoftPC runtime, independent
Windows frame latency or physical display validation claimed.
