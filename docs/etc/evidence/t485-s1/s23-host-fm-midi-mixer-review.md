# S23 P74 FM, MIDI and mixer review

Whole-file review, cached build, dual publication and targeted checks passed.
[Delivery receipt](s23-p74-result.json).
[Raw evidence](s23-host-fm-midi-mixer-points.json) records fixed XP objects,
hashes, original and current ranges, superseded rows and dispositions.

Only nt_sbfm.c belongs to the original429 differing host files (file307).
nt_sbmid.c and nt_sbmxr.c were byte-exact at S22 and changed during later audio
repairs; these are coupled reviews, not additional progress in that denominator.

| File | Nonerror before | After | Delta |
| --- | ---: | ---: | ---: |
| nt_sbfm.c | 13 /18 | 3 /6 | -10 /-12 |
| nt_sbmid.c | 1 /5 | 1 /4 | 0 /-1 |
| nt_sbmxr.c | 4 /17 | 4 /14 | 0 /-3 |

## Complete-file conclusions

FM X06029-X06038: restore original layout; four proved excluded original
branches remain error-only, with padding instead of redundant line directives.
254 matching original nonblank lines retain their diagnostic mapping. Selected
code tokens do not change. Raw whole-file differences13/65 become12/82 because
excluded-body padding changes raw alignment; the primary nonerror count shrinks.

FM X06039-X06041: the actual B provider in compat/vdm_control.c returns
STATUS_NOT_IMPLEMENTED. Original OpenFMDevice ignores that failure and sets
FMActive TRUE. FMPortWrite then calls WriteFile on an absent/unsupported native
FM handle; failure prevents the software timer update. This is the concrete
modern-kernel boundary, not an assertion that all original code is defective.
Keep two NT_SUCCESS assignments and omit the final unconditional TRUE. No new
adapter is needed. Existing fm_service_fixture links the actual product object
and provider, covering missing/capability-failed/open-failed/opened devices,
timer status and repeated cleanup. Residuals require owner disposition.

MIDI X08221: BufferMidi's completed endpoint must advance, align and wrap before
SendMidiRequest. The original sender compares NextCopyPosition to LastCommand;
leaving LastCommand at the current record start delays the final complete
message. Existing before/after evidence records exit4 then0 in the actual
assembler; sound-midi tests premature delivery, normal completion and ring
wrap. All three updates have distinct necessary effects. Remove only the added
explanation, leaving the original source and line mapping intact. See the
[original investigation](s23-rmm-compatibility.md). No new state or queue.

Mixer: all four current differences were absent from the point register despite
being present in the file census; now register the actual declaration, two
setter notifications and getter. The existing HWaveOut WinMM path is not the
active PCM stream. Removing these notifications loses master/voice updates;
removing the getter loses both initial-open and later gain. SbApplyMixer remains
in the same C host component and calls the existing B PCM API. Inline the
fixed two calls of newly added MixerGain into the getter, using unsigned
constants to retain modulo32 arithmetic, including zero-level underflow and
low16 result. This is structural simplification, not a new volume policy.
Restore diagnostic anchors after the three existing insertions; no useless
EOF anchor. 230 matching original nonblank lines remain mapped. No original
function, data table or condition is removed.

## Scope and verification

No guest, archive or layer dependency changes. FM and MIDI final-object code/relocations are unchanged. Mixer code differs,
so actual before/after product objects were compared over all65536 BYTE input
pairs: exact131072-byte output equality and131072 setter notifications each.
Existing FM/MIDI/VDM-service fixtures passed on final objects.
Whole-file review completed before the cached full build. Ordinary targeted
delivery applies; the next Full checkpoint remains file310.

## Delivery totals

Original scope307/429;6048/7321 initial points reviewed,1273 remaining.
Global nonguest1340/797 byte-identical/999 nonerror-identical/341 different;
3032points/40249lines (32426 removed+7823 added). Batch-10points/-16lines;
cumulative reduction5263points/6830lines. Eight residuals remain pending;
all865 pending rows synchronized. All3086 source hashes reconciled and1746
guest originals unchanged. No new outward dependency or guest rebuild.
