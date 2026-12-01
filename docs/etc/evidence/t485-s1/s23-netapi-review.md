# S23 P81 NetAPI mirror review

File337: vrnetapi.c, XP blob809bfe55d0b71fb2c204522e02b4765cbb0d017c.
Nonerror78points/125lines becomes14points/60lines: reduction64/65.
Raw151/840 becomes119/1266; original excluded-span padding remains visible
in raw measurements. All74 original exclusions are unchanged.
[Point evidence](s23-netapi-points.json).

## Complete retained units and boundaries

VrGetCDNames, VrGetComputerName and VrGetUserName retain the original NetAPI
queries, conversion routines, status conventions and cleanup order. All other
selected functions and declarations remain original. The unused original
structurePointer declaration is restored; lack of use was not deletion evidence.
No algorithm moved into an adapter and no new exclusion was introduced.

Original POINTER_FROM_WORDS calls vrdisp.c::_inlinePointerFromWords, then
softpc.h GetVDMAddr, Sim32pGetVDMPointer and c_GetLinAdd. The last routine
translates one linear address and returns a physical host pointer; it has no
range parameter or following-page validation, and failed translation returns
physical0. A host memcpy/strcpy across that pointer cannot follow discontiguous
guest pages. This is a concrete address-space boundary, not a rule inferred
from the current adapter. The existing bounded guest-memory provider handles
the full range; retained call-site adapters avoid unbounded raw guest writes.

CDNames must read each far field immediately before its write: earlier output
can alias a later pointer field. Retain uint32_t far targets, sequential prefix
reads, clear-before-copy and one cleanup label. All failure paths free NetAPI
allocations and preserve the original no-error-return ABI. Do not prefetch all
three fields or invent a new status. Original Unicode len is not ANSI byte
length: a CP932 character occupies2 bytes plus NUL, whereas len+1 is2.
The existing strlen-based copy includes the complete encoded text.

ComputerName retains the public API output length plus NUL and reports the
existing invalid-address failure without overriding it with success.
UserName retains BX0 and the original character gate; the OEM helper additionally
checks encoded bytes including NUL against CX. No copied guest string is
published on too-small capacity. The original allocation is still freed once.

Actual-provider cases in test/mvdm-host/vdmredir/redirector_netapi_provider_test.c
cover DBCS, zero/exact/short capacities, invalid destinations, NetAPI failure,
aliased and overlapping CD fields, original register ABI and frees. Capacity
tests also exercise partial-range failure. Prior controlled and real guest
evidence is [T430 completion](../m0-t430-s4-redirector-copy-completion.md); it is
not substituted for this batch final-package verification.

## Residual points

| ID | Original line | Remaining point/lines | Disposition |
| --- | --- | --- | --- |
| X06268 | 87 | 1/2 | Existing bounded transfer/byte-capacity boundary; pending owner decision |
| X06271 | 198 | 1/2 | Existing bounded transfer/byte-capacity boundary; pending owner decision |
| X06273 | 226 | 1/4 | Existing bounded transfer/byte-capacity boundary; pending owner decision |
| X06274 | 229 | 1/4 | Existing bounded transfer/byte-capacity boundary; pending owner decision |
| X06275 | 237 | 1/6 | Existing bounded transfer/byte-capacity boundary; pending owner decision |
| X06276 | 245 | 1/4 | Existing bounded transfer/byte-capacity boundary; pending owner decision |
| X06277 | 247 | 1/4 | Existing bounded transfer/byte-capacity boundary; pending owner decision |
| X06278 | 255 | 1/6 | Existing bounded transfer/byte-capacity boundary; pending owner decision |
| X06279 | 262 | 1/4 | Existing bounded transfer/byte-capacity boundary; pending owner decision |
| X06280 | 264 | 1/4 | Existing bounded transfer/byte-capacity boundary; pending owner decision |
| X06281 | 272 | 1/6 | Existing bounded transfer/byte-capacity boundary; pending owner decision |
| X06282 | 280 | 1/2 | Existing bounded transfer/byte-capacity boundary; pending owner decision |
| X06286 | 351 | 1/7 | Existing bounded transfer/byte-capacity boundary; pending owner decision |
| X06293 | 515 | 1/5 | Existing bounded transfer/byte-capacity boundary; pending owner decision |

No remaining point is retained solely for #line. Associated mappings follow
necessary declarations/calls; original excluded-arm fragments are eliminated.
The layout phase checked2803 original retained line mappings. Restoring the
declaration replaces two lines with two lines and preserves subsequent mapping.
Final compilation and runtime verification remain pending.

Batch local7files, reduction125points/126lines; delivered330/429 remains.
Global1340/797byte-identical/1021nonerror-identical/319different;
2766points/39918lines. Cumulative including local5529points/7161lines.
Pending903; initial points examined6350/7321 including local,971remaining.
Next vrnetb.c; Full checkpoint340.

## Final P81 delivery

Cached build0, dual26 hashes, three redirector native suites and Full32/32
passed. [Receipt](s23-p81-result.json) supersedes local delivery status above.
340/429 delivered; global2680points/39835lines; batch-211points/-209lines.
