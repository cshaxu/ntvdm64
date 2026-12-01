# S23 P75 security and speaker original restoration

Whole-file review and final cached build/publication/targeted checks passed.
[Delivery receipt](s23-p75-result.json).
[Raw objects, hashes and superseded points](s23-host-security-sound-points.json).

| File | Nonerror before | After | Delta |
| --- | ---: | ---: | ---: |
| nt_sec.c | 5 /5 | 0 /0 | -5 /-5 |
| nt_sound.c | 6 /16 | 0 /0 | -6 /-16 |

## nt_sec.c, original differing file308

X06042-X06046 were diagnostic anchors after five original excluded branches.
Restore original selected bytes and line positions with padding inside those
same error-only branches. Preserve all five original conditions and errors.
The113 matching nonblank selected lines remain at original logical positions.
No function, declaration or algorithm changes. Raw differences10/466 become
29/862 because excluded bodies retain physical spacing; nonerror is0/0.

## nt_sound.c, original differing file309

Four original SessionId tests were replaced by a local InSessionZero helper;
another point adds the helper, and one supplies an exclusion-related anchor.
X06047 is the anchor; X06048 is the helper; X06049-X06052 are the four tests.
The actual NtCurrentPeb provider is compat/opennt_support_rtl.c, returning
OPENNT_SUPPORT_PEB from opennt_support_thread.h, not a native PEB cast. That
finite carrier omitted SessionId. Thus immediate restoration alone would lack
the declared field. That is not proof that four caller edits must remain.

Extend the existing B carrier with ULONG SessionId; the existing NtCurrentPeb
refresh obtains it through ProcessIdToSessionId(GetCurrentProcessId()). Failure
projects ULONG(-1), preserving the former helper's nonzero-session selection.
No cached process-session identity, new provider, callback, queue or alternative
state machine. B uses only modern Win32; C restores the original provider call.
The SDK winternl.h itself recommends these two APIs instead of raw PEB offsets.
Existing callers retain their original fields; the new field is appended to
this internal source ABI and all consumers are rebuilt.

Delete InSessionZero and restore the four original conditions in InitSound,
OpenBeepDevice, LazyBeep and PlayContinuousTone. Preserve the original device
open, Beep, IOCTL, lock and cleanup algorithms. Restore original spacing around
the three existing error exclusions;361 matching selected nonblank lines have
original logical numbers. No original function/data/condition is removed.
Raw differences9/83 become9/114; nonerror is0/0.

This replaces a caller-specific helper and four modifications with one field
and three executable provider lines, inside the existing projection mechanism.
It is not an equal-complexity shim transfer. No guest or new outward dependency.

## Verification

Cached full build of all consumers; dual publication and26 hash checks; actual
PEB/environment projection fixture extended to compare the session against the
public provider; native failure-path projection checks and affected Product
gates. nt_sec object code/relocations compared with the delivered predecessor.
Do not claim Session0 audible output or speaker hardware from an RDP run.
This is an ordinary batch at309; the next Full remains310.

## Delivery totals

Original scope309/429;6059/7321 initial points reviewed,1262 remaining.
Global nonguest1340/797 byte-identical/1001 nonerror-identical/339 different;
3021points/40228lines. Batch-11points/-21lines; cumulative reduction5274/6851.
Both files have zero nonerror differences. Pending count865 unchanged; all3086
source hashes reconcile and1746 guest originals remain exact.
