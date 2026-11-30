# S23 support and system layout recovery

P53 covers ordered files227-230: support/terminat.c, support/time_day.c,
system/at_dma.c and system/cmosnt.c. The baseline is the pinned XP SP1 raw
Git object for each file. No guest source or binary changes.

## Complete-file conclusions

terminat.c starts at16 nonerror points/19 lines. Fourteen one-line diagnostic
fragments can be removed by restoring original nonexcluded layout. X03117's
extra SbTerminate declaration is redundant: the original included sndblst.h
already declares VOID SbTerminate(VOID). The actual x86 worker compile rule
includes that original base/inc directory and no competing sndblst.h exists
in the selected source roots. Restore the original declaration group rather
than move or duplicate this declaration elsewhere.

X03118 remains the sole pre-cleanup authorization point. The original
terminate body immediately destroys Sound Blaster, COM/LPT, disk, video and
memory resources before calling host_applClose. In this product those resources
still have service-managed producers. The B provider
compat/mvdm_softpc_worker_exit.c waits for the existing worker-close/service
event, closes VM admission and retires producers on the authorized cleanup
thread before requesting frontend close through the existing control binding.
Its prerequisite is absent from the standalone original terminate algorithm;
waiting only in the later host_applClose is too late for these earlier frees.
The existing F lifecycle provider binds the service actions and cleanup owner;
no new outward symbol, queue, state machine or callback is introduced here.

Retain the existing two-line declaration/call and one original #line62
correction. The correction maintains the retained call boundary's diagnostics;
diagnostic offsets do not justify retaining the functional call. The evidence
for the call is the concrete pre-cleanup lifetime boundary above. The existing
console_client_test natural-exit, natural-loss and natural-console cases
exercise authorization before cleanup and same-thread reentry; they are
supporting boundary tests, not substitutes for final-package Full retirement.
All14 original excluded branches retain their error markers and ancestry.

time_day.c22/22, at_dma.c15/15 and cmosnt.c2/2 contain only diagnostic layout
differences outside their22,15 and2 proved original exclusions respectively.
Restore all nonexcluded original bytes and positions. Whole-file comparison
also checks unchanged selected nonblank source and identical error markers.
RTC/BIOS time, CMOS, DMA ports, transfer direction/wrap and sound position
queries are not modified. Original unused selected declarations/code remain.

## Verification and delivery

[P53 receipt](s23-p53-result.json) records cached full build0, dual26 hashes,
final-package Full32/32, source3086/guest1746 and UUID-only test isolation.
DOS/WOW audio and Win31/Win95 WAV/MIDI remain included. Census attempts retain
the stale-script mapping error and final tracked-tool correction; no product
source was changed for this statistical correction. Residual X03118 remains
pending owner disposition. Full checkpoint230 is complete; next240.

## Measured source result

[Original objects and stable point IDs](s23-support-system-points.json): terminat16/19 to1/3; time_day22/22 to0/0; at_dma15/15 to0/0; cmosnt2/2 to0/0. Batch-54points/-55lines. Global1340files,797byte-identical,960nonerror-identical,380different,5690points/43912lines (33241deleted/10671added). Progress230/429 files,3174/7321initialpoints,4147unreviewed. Pending582, approved0. Cumulative delivered reduction2605points/3167lines includes this batch54/55.
