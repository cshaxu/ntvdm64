# T500 S18 Sound Blaster ownership investigation

Closed by owner direction as an isolated investigation on 06391dd8b.
The owner introduced this audio question after the [S17 DOS tests](../etc/evidence/t500-s17.md).
No audio candidate was adopted. No tracked source, test, build, ABI,
guest or release input changed. The [new queued investigation](../history/m0-t501-proposal-mvdm-native-host-services-001.md)
starts with the original MVDM boundary.

## Results and limits

The active DMA body computes the step in DmaDataToDsp. Both CPU profiles
retain DspProcessBlock in the preprocessed file and object but omit it
and its legacy thread from the final link map. Restoring the XP Incx
assignment on the active path reactivated two conditional yields.
For 100,000 position queries at 4096 bytes, six rounds covering both
directions gave SPC386/SPC486 median milliseconds of 65.21/68.50 for
current, 178.80/256.99 for C1 and 62.58/62.46 for C3G. C3G preserves
the compile guard and one yield. It raises effective XP differences
from 33 groups and 402 lines to 40 and 496, with eight fewer added
lines and 102 more deleted lines. The lower-level F experiment measured
43 groups and 484 lines. No choice minimized both measures.

Eight initial and four further candidates linked on both CPU profiles
and passed the isolated device fixtures. The initial DOS experiment
observed both tones and both IRQs in 30 runs, and the second in 15.
The isolated short DOS root and AUTOEXEC entry bypassed a long path
failure. The subsequent outer COMMAND failed, so this does not certify
normal launch. The initial ten instrumented runs accepted 8000 frames
but only 5840–7233 had been consumed when the completion retry limit
was reached. The current implementation shared this observation.
End-of-audio integrity remains unproven.

An isolated x86 probe used the local MVDM WinMM loading, selection, format,
open, write and position functions with the installed DLL. Five format
queries passed. At 8 kHz the 16 real headers completed at position 8000
after 1016 ms. Reopen and reset while queued passed. The probe supplied
its own header management. No original playback thread or complete Win95
path was validated. The non-MVDM screen found four differing return
codes across 834 distinct table inputs on both x86 and x64, including
C000000E mapping to 2 locally and 433 on the host. TEB side effects were
not compared. Local experimental files under ignored build/t500-s18
are disposable and are not build or acceptance dependencies.

## Delivery and multitask handoff

Reused [S16 Full](../etc/evidence/t500-s16-results.json), 38/38, and
the subsequent S17 test-only controls. No production changes followed
3751d29c3. The release manifest SHA-256 was
cefb61b3b4cbea157c55bf5a80a3f073a0f2e17d45ec247e60e81a3b09afe584.
All 13 files matched it in assets/release and O:/WINNT/system32.
No new Full or publication was needed.

The [B2 delivery](m0-t500-s14-closure.md) and [worker ownership change](m0-t500-s15-closure.md)
preceded the [Win95 overwrite repair](m0-t500-s16-closure.md).
The separate editor timeouts and empty files, redirected drive isolation
and [seven temporary dependencies](../etc/evidence/t500-reopened.md#s9)
have no new disposition. Audio evidence grants no multitask exemption.
