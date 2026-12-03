# S23 P30: CPU interfaces and FPU files104-110

Reference: fixed raw XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Follow the existing DIR order. Original guest source and binaries are unchanged.

| File | IDs | Before points/lines | After | Decision |
| --- | --- | --- | --- | --- |
| ccpusas4.h | X01102 | 1/1 | 0/0 | Restore original nonexcluded layout |
| cmpxchg.c | X01103 | 1/1 | 0/0 | Restore original nonexcluded layout |
| cpu4gen.h | X01104-X01318 | 215/215 | 0/0 | All215 differences are inserted numeric line directives; restore the entire original nonexcluded layout |
| fpu.c | X01319-X01322 | 4/7 | 1/4 | Restore three line fragments; keep actual FIST64 rounding repair pending |
| gdpvar.h | X01323 | 1/1 | 0/0 | Restore original nonexcluded layout |
| in.c | X01324 | 1/1 | 0/0 | Restore original nonexcluded layout; IN bodies unchanged |
| invd.c | X01325 | 1/1 | 0/0 | Restore original nonexcluded layout |

## Whole-file mechanical restoration

The six zero-difference files are compared byte-for-byte against their registered
raw Git blobs outside the already-evidenced original error branch bodies. The
restoration keeps each existing error directive under its original conditional
framework, with blank slots inside the excluded body preserving original source
positions. It does not restore unsupported PIG/SPC486/SFELLOW execution, add
guards, delete original declarations or change macro values. The original
selected CPU interface, including its unused declarations, remains intact.

The raw diff includes changed excluded-body layout and is reported independently
in the receipt. This is not additional functional restoration. Main nonerror
statistics retain all newline/EOF/line differences; no normalized substitute
conceals differences. Matching meaningful source is unchanged for all seven
files. The FPU proof checks5385 matched original nonblank lines, with zero
diagnostic mapping differences. Line drift is not a retention justification.

## X01322 FIST64 rounding

The original M64I branch passes the unrounded TOSPtr->fpvalue to CVTFPHI64.
It converts the resulting integer back, then compares it to npx_rint of the
original value. With fractional input, conversion and comparison can disagree;
the original code reports invalid conversion and writes integer indefinite.
The pointer itself has the correct type. The issue is the missing rounding
operation, not a modern pointer-width or ABI mismatch.

The fixed XP object has the same expression as the original reviewed in the
[actual CPU negative control](../../../../docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r0467-r0472-fpu-review.json).
That historical original-rounding object fails4/16 cases: nearest modes for
positive/negative2.75 and directed modes where truncation differs from rounding.
Integer and truncate cases pass. It executes original FLD/FISTP in CCPU and
records the actual selected original FPU object; it is not a replacement FPU.

The retained two statements set FPRes=npx_rint(TOSPtr->fpvalue), then pass
&FPRes to the existing CVTFPHI64. Both helpers, representation access, exception
state and final stores remain original. Changing CVTFPHI64 globally instead
would affect its other conversion consumers and bypass their own explicit
rounding choices. Thus the local operation is the smallest demonstrated repair.
The original-line reset is within this existing functional diff point. No new
arithmetic shim, state or provider is introduced. The residual remains pending
owner decision; an audited repair is not blanket approval of its retention.

## Validation and delivery

Fresh final-source tests execute the existing16-case real CCPU FIST64 fixture
and x87 layout fixture, followed by final-package Full at the110-file checkpoint.
The old original-negative run is reused as historical evidence, not claimed
rerun. Sixteen cases establish the selected four rounding modes and signed
integer/fraction examples, not comprehensive x87 conformance.

Complete all seven files before cached full build, dual publication, targeted
tests and Full. The existing desktop runner uses an explicit separate Win95
probe destination to avoid another session's q95. Sealed owned-copy P16 registry
inputs and the previously accepted Win95 exit1 boundary remain explicit. The
final receipt reports package/source identities, raw and nonerror file deltas,
global statistics, cumulative progress and actual delivery results.
