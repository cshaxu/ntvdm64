# T494 S3 approved source, build and ABI changes

The baseline is `406ef2a3b` and S2 package
`75A39CBB-4C12-4588-B8CF-F10312CDBB4F`. The owner approved all
[five follow-on candidates](t494-s3-follow-on-candidates.md) and ordered
cached full build, dual publication, unfiltered Full, commit and push.

| Change | Delivered source and build behavior |
| --- | --- |
| NTVDM ABI | Retire the two research names and their authored function bodies. Pin all 314 surviving names in the existing ordinal ledger and reserve the former slots 142 and 146. The shared page-domain and active graph-observation helpers remain in use. |
| WOW32 ABI | Correct the DLL export declaration on the five compile instances proven to emit the incidental exports. Generate explicit ordinals for all 29 retained names from the original DEF and the product's ordinal ledger. Resolve the COMM aliases once, and preserve the hidden-init fixture's ordinal when it substitutes the name. The two internal ANSI display providers stay in their C1 source. |
| WOW32 build | Remove the production `probe.c` compile/link edge. The original `probe.c` and its dedicated fixture remain. |
| WOW HWND representation | Reuse a B predicate at the five short-carrier checks. Preserve each caller's null, pseudo-handle, generation, live ownership and publication semantics. |
| NT I/O | Expand the existing SDK-facing declaration subset and drop ten GetProcAddress forwarding bodies. Original callers issue direct NTDLL imports and keep their own completion record. Preserve mapped drive selection, OEM encoding and the existing guest file policy. The native fixture covers the call and ABI declarations, and a real asynchronous directory fixture checks event and APC completion and a failed query. |

The original `mvdm-host` and `non-mvdm` trees have no source changes,
so the non-excluded XP SP1 mirror delta is zero points and lines.
The original guest source and `assets/winnt.zip` are unchanged.

The [architecture, display and RTL review](t494-s3-architecture-display-rtl.md)
continues to document the original display route and the OEM encoding
counterexamples. The test host still has no 8-bpp display mode. The S3
delivery retains that environment limit and the earlier contract test;
it does not claim a hardware 8-bpp switch.

## Verification detail

The 347 A/B compiler-object checks passed across all eight build graphs.
Static inspection of the finished worker confirmed all ten direct NTDLL
imports. Export checks verify the complete name/ordinal tables and
that each retired ordinal is unavailable.

The first Full attempt stopped on the new directory fixture. In an
eight-run A/B per binding on the same x86 host, both direct import and
dynamic lookup reproduced a pending directory query that delivered a
successful completion record and byte count while its data buffer
retained the prior bytes. The fixture now checks the native event and
APC completion contract independently of the payload, and checks the
exact payload on the synchronous handle used by the original DEM
enumeration. The production calls and published package were unchanged
between these attempts.

The initial repository publication rolled back after the installed
transaction committed and then failed to remove five old files.
Restart Manager identified four mapped old-package processes by file
identity. Their resolved executable paths were the committed
transaction's backup paths. The verified package was reapplied to the
repository, then only the identified old process instances were retired,
and the committed transaction was cleared. The final hashes verified
against the same publication manifest at both destinations.

## Closing result

The cached full build produced package
`A64F187C-A326-4982-9BF7-5C346231DA1D`. Its 13 host image hashes match
the manifest in both `assets/release` and `O:/WINNT/SYSTEM32`, for 26
matches. The [unfiltered Full receipt](t494-s3-full-verification.json)
records 37/37 passing gates, including 597 unit executions, in 568.926
seconds. The Win95 desktop and FATADD gates used the verified
`O:/drivec/WINDOWS` installation source.

NTVDM exports decreased from 316 to 314 and WOW32 from 49 to 29.
Surviving name ordinals and all retired slots were checked against the
final PE images. Compat C and header code decreased by 215 lines.
The non-excluded XP SP1 mirror delta is zero points and zero lines.
S3 delivered this package before the owner approved
[T494 closure](../../history/m0-t494-closure.md).
