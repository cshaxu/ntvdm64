# S23 P81 named-pipe review

File339 vrnmpipe.c uses XP blob5c9adaa0b1b9f06bdf9d21387865388374ec0adf.
Nonerror90/128 becomes9/50, reduction81points/78lines. Raw170/723 becomes
105/1036 due to original excluded-span padding. All80 exclusions unchanged.
Layout proof checks2129 original line mappings. The subsequent error expression
shortening precedes the same #line831 and leaves later mappings unchanged.
[Point identities](s23-pipe-points.json).

## Complete units and evidence

All selected original functions remain. There is no unregistered function or
table omission. The only removed operations are the original raw guest pointer
decode and asynchronous pointer assignments, replaced in the same request chain.

XP830: WaitForSingleObject can return WAIT_OBJECT_0 even when pending I/O
completes with ERROR_BROKEN_PIPE or ERROR_MORE_DATA. Original code ignores
GetOverlappedResult's Boolean/error, leaving wait success in Error and reporting
success to DOS. This follows directly from the two different native API return
contracts and actual control flow. Preserve the final error and re-evaluate
success/more-data before returning byte count. The former three-line if body
is reduced to an equivalent two-line conditional assignment. It invokes
GetLastError only on failure; on success Error remains unchanged. Cancel/timeout
and handle removal remain original. This is a functional error-propagation fix,
not a claim that every asynchronous pipe failure has been reproduced in P81.

XP1339 and1512: native ReadFile/WriteFile receives a buffer that must stay
valid through asynchronous completion. GetVDMAddr returns the current mapped
physical pointer; guest execution can change the mapping before completion.
The existing adapter copies write input into request-owned staging and retains
numeric guest locations with owner/epoch for read output. Original three raw
reads cannot be restored merely because their values are now unused: they
would dereference guest memory before the checked decode. The original
Buffer/ANR/Type2/Semaphore fields preserve their distinct guest meanings.
Original internal assignments have moved into the one existing decode, not
another lifecycle state machine. Failed preparation closes hEvent and frees
the packet before it enters the original queue.

XP1607/1711/2144: the three original disposal branches respectively handle
submission failure, delivered guest notification, and completion without a
callback or failed writeback. Each retires the single attached staging owner
before LocalFree; deleting any release leaks it. No extra queue or polling is
introduced. Original pending-I/O scheduling and cancellation remain unchanged.

XP2106/2126: complete commits read payload before original error/count words,
rejects stale owners and bad destinations, and returns failure if publication
fails. Do not queue a guest notification after such failure. Replacing this
with original direct word stores would lose payload copyback and bypass guest
range/owner checks. Existing request identity is reused; no second completion
authority is added. The include at XP140 declares exactly this provider.

The [T430 evidence](../m0-t430-s4-redirector-copy-completion.md) records actual
adapter ordering failures, repaired negative tests and real guest async read/
write callbacks. Current tests include redirector_async_publication_test.c
(payload/error/count order, partial failure, cancellation and stale owner) and
redirector_netapi_provider_test.c linked with this original pipe unit. P81
will rerun the affected targets and final-package Full; historic passes do
not certify this package. Residuals remain pending owner decision.

## Residual register

| ID | XP line | Remaining point/lines |
| --- | --- | --- |
| X06350 | 140 | 1/2 |
| X06364 | 830 | 1/6 |
| X06376 | 1339 | 1/4 |
| X06384 | 1512 | 1/26 |
| X06388 | 1607 | 1/2 |
| X06393 | 1711 | 1/2 |
| X06407 | 2106 | 1/4 |
| X06410 | 2126 | 1/2 |
| X06412 | 2144 | 1/2 |

## Final P81 delivery

Cached build0, dual26 hashes, three redirector native suites and Full32/32
passed. [Receipt](s23-p81-result.json) supersedes local delivery status above.
340/429 delivered; global2680points/39835lines; batch-211points/-209lines.
