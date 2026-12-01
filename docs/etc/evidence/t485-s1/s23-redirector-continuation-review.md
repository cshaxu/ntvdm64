# S23 P81 redirector continuation

Ordered files331-340 are audited locally, not delivered. Seven layout files
are restored; vrica.h retains one evidence-backed ABI point pending decision.
The interleaved [NetAPI file](s23-netapi-review.md) has its own complete review.
The [named-pipe file](s23-pipe-review.md) has its own lifecycle/error review.
[Raw measurements and original identities](s23-redirector-continuation-points.json).

| File | Nonerror before | After | Preserved exclusions | Verified line mappings |
| --- | --- | --- | --- | --- |
| vrdlcpst.c | 19 points / 19 lines | 0 / 0 | 19 | 2954 |
| vrdll.c | 3 points / 3 lines | 0 / 0 | 3 | 75 |
| vrinit.c | 1 point / 1 line | 0 / 0 | 1 | 528 |
| vrmisc.c | 2 points / 2 lines | 0 / 0 | 2 | 67 |
| vrmslot.c | 36 points / 36 lines | 0 / 0 | 36 | 964 |
| vrnetb.c | 4 points / 4 lines | 0 / 0 | 4 | 378 |
| vrputil.c | 1 point / 1 line | 0 / 0 | 1 | 141 |

All seven files preserve every selected nonblank token, complete function and
declaration. Original excluded arms retain their existing #error and original
conditional framework. Blank padding restores original physical positions,
removing redundant #line differences without changing the selected algorithm,
callback ABI or ownership. Diagnostic drift is not evidence to retain a diff.
No new exclusion, shim, guest modification or component dependency is added.

Raw counts remain separately recorded: vrdlcpst.c changes38/165 to45/202 and
vrdll.c6/73 to9/122. Padding within excluded spans explains those increases;
vrinit.c raw2/6 stays2/6; vrmisc.c4/11 becomes4/10; vrmslot.c72/251
becomes38/354; vrnetb.c8/37 becomes5/56; vrputil.c2/3 becomes1/2.
These seven layout files reduce nonexcluded differences by66points/66lines.

Local global population:1340 nonguest files,797 byte-identical,
1023 nonerror-identical,317 differing,2680points/39835lines. Cumulative
reduction including these local edits5615points/7244lines. Delivered remains
330/429; ten further files locally audited. Pending decisions912.
Batch reduction including NetAPI and named pipes211points/209lines.
Initial points examined6445/7321 including local;876remain.
No runtime verification or publication is claimed for these local edits.
Last Full checkpoint330; Full340 is due. Complete delivery before continuing.

## vrica.h: X06228

Fixed XP object7282e3d4d764c169a364901b842d161575d6059e declares an
implicit-int default-convention function at line24. Current declaration adds
void and __stdcall; nonexcluded difference remains1point/2lines. No exclusion
or diagnostic directive is involved. Three live VrRaiseInterrupt,
VrEoiAndDismissInterrupt and completion paths call this exported service.

Actual product vrinit.c compilation was repeated in build-owned copies with
the original header, current header and original header plus /Gz. All three
compile successfully. Original caller emits _call_ica_hw_interrupt followed
by add esp,0Ch; current emits _call_ica_hw_interrupt@12 with no caller cleanup.
The selected export in tools/build/worker/exports.cmake resolves to
_mvdm_public_ica_interrupt@12, whose C implementation delegates to
ica_hw_interrupt. A name-only alias cannot correct double stack cleanup.
The /Gz alternative also changes VrInitialize and VrQueueCompletionHandler
from cdecl to stdcall, altering independent internal callers. The explicit
single declaration avoids a translation-unit ABI change or extra trampoline.

This is the required modern worker public-DLL ABI boundary, not a claim that
XP source was defective. The responsibility (deliver an ICA interrupt),
original limitation in this selected compilation (caller-cleanup ABI), and
current minimal adaptation (one declaration) are distinct. No new code or
adapter was introduced. Original void provider semantics are stated explicitly;
the caller does not consume a return value. Remaining adaptation awaits owner
disposition; local compilation is not final-package runtime validation.
Evidence commands, compiler outputs and disassembly hashes are recorded in
[ABI proof](s23-vrica-abi-proof.json).

## Final P81 delivery

Cached build0, dual26 hashes, three redirector native suites and Full32/32
passed. [Receipt](s23-p81-result.json) supersedes local delivery status above.
340/429 delivered; global2680points/39835lines; batch-211points/-209lines.
