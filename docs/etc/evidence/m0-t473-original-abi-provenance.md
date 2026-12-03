# non-mvdm original ABI declarations

This document preserves the former declaration-cohort provenance. Its old
physical-layout statements are historical: the selected sources now share
their original relative paths under `src/non-mvdm`; three unselected full
header copies remain in Git history, not as current duplicate source files.

T433 S5 OPENNT-HOST-066 changes only the two process-local CSR capture-table
pointer element declarations in source/public/sdk/inc/ntcsrmsg.h to ULONG_PTR.
The original x86 element/header layout is unchanged; native64 capture uses
matching full-width metadata. This is not a wire declaration widening or an
original CSR transport admission. The source owner registers its matching
allocation/alignment/storage expressions in non-mvdm/README.md.

This subtree retains the original declaration cohort previously located under
`src/opennt-abi/source`. Shared project-owned compatibility declarations and
bindings now live separately in `src/compat`. The original host source cohort
lives in `src/non-mvdm/host`; three same-named headers differ and both source
cohorts are intentionally preserved. Registered source differences remain.

## Layout and provenance

- `public/...` and `private/...` preserve only logical upstream
  topology; neither source-tree nor edition names appear in product paths.
- [T283 S1 selection ledger](../../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/operations/ledgers/m0-t283-s1-platform-abi-selection-ledger-001.tsv)
  records the exact selected source/hash, rejected corresponding candidate and
  basis for every header. The companion [canonical import manifest](../../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/operations/ledgers/m0-t283-s2-platform-abi-canonical-import-manifest-001.tsv)
  records each selected logical product path.
- [T274 S2 import manifest](../../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/operations/ledgers/m0-t274-s2-platform-abi-import-manifest.tsv)
  is retained as the historical initial-import record; T283's canonical
  manifest is the current selection authority.
- [T274 S2 direct-include ledger](../../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/operations/ledgers/m0-t274-s2-platform-abi-direct-include-ledger.tsv)
  records every scanned direct declaration need and its disposition.

The component presently contains the 24 resolved direct platform
headers plus three package-led DEM declaration carriers (`ntdddisk.h`,
`ntddstor.h`, and `ntioapi.h`) recorded by
[T280 S8](../../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/operations/ledgers/m0-t280-s8-platform-declaration-import-manifest.tsv).
CRT and public SDK headers remain toolchain inputs; ambiguous, generated, and
unresolved include forms remain explicit ledger rows for their owning MVDM
package rather than speculative copies.

T281 S1 selected the byte-exact public internal `vdm.h` from the OpenNT
baseline after checking the reached `VdmServiceClass` layout used by original
`softpc.new/host/src/nt_bop.c`; its hash and target path are recorded in the
same manifest. This supplies declarations only and does not admit monitor,
selector, or provider behavior.

T282 S2 selected public internal `vdmapi.h` and byte-exact PIF `pif.h` for
the original COMMAND package. `vdmapi.h` supplies the `VDMINFO` and
`GetNextVDMCommand` declarations; `pif.h` supplies only the historical PIF
layouts. Neither import supplies a callable VDM API, PIF provider, selector or
runtime route. Their hashes and original callers are recorded in the same
manifest.

T282 S3 selected byte-exact public internal `winconp.h` for original COMMAND
keyboard-layout declarations. It does not enable keyboard policy, registry
access, console initialization, a `54:0E` provider or guest-memory writes.

T309 S2 P3 selected byte-exact public internal `conapi.h` for the original
SoftPC-host PIF/error/console source cohort. It supplies declarations only;
private Console/CSRSS operations remain named adapter or product-boundary
decisions and this import enables neither a console product shell nor a VDM
route.

T335 S3 selected byte-exact public internal `wowuserp.h` for the reached
original WOW32 declaration closure of `walias.h` / `wcall16.c`. It carries
USER-to-WOW function-table declarations only; it neither imports USER/GDI
implementation nor enables a GUI, WOWEXEC, CSRSS, or callback-product route.

The same selected WOW32 compile closure carries byte-exact public internal
`winuserp.h`; it supplies the historical `PFNW32ET` declaration consumed by
`wowuserp.h`. It does not import USER/GDI behavior or enable a GUI route.

T291 S5 P3 selected byte-exact public SDK `ntcsrsrv.h` for the original
OpenNT BaseSrv VDM package now mirrored in `opennt-host`. It is only the
declaration carrier for the original CSR server shapes; it neither recreates
CSR nor enables a BaseSrv runtime route. Its source/hash/final-disposition row
is `OPENNT-PLATFORM-FILE-0001` in the shared host tracker.

T290 S3 selected byte-exact public internal `align.h` for the reached original
Redirector named-pipe provider.  The newer OpenNT cohort preserves its
historical macro names while using `ULONG_PTR` alignment arithmetic on both
supported host widths.  The differing OpenNT-4.5 private candidate is recorded
in the canonical import manifest; this is a source-cohort selection, not an
adapter or source-body divergence.

T290 S5 selected the complete byte-exact OpenNT
`public/internal/ds/inc` declaration package under
`source/public/internal/ds/inc`. This preserves the historical declaration
cohort required by the original Redirector NetAPI source without importing a
Lanman implementation, server, RPC service, or Redirector route. The
package-selection record and per-file source/hash manifest are
[here](../../../docs/etc/evidence/historical-audits/documentation-archive/20260910/strict-topology/etc/operations/m0-t290-s5-ds-declaration-package-selection-001.md.txt)
and
[here](../../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/operations/ledgers/m0-t290-s5-ds-declaration-package-manifest-001.tsv).

T325 S2 selected byte-identical `apiworke.h` under
`source/private/ds/netapi/rpcxlate` for the original `vrremote.c` local
computer fallback. It supplies only API-worker constants; it does not select
or enable RAP, Xs, Rx, SMB, or a network provider.

The same S5 compilation closure selected exact OpenNT
`public/internal/base/inc` and `public/internal/net/inc` declaration cohorts.
They supply the original `smbgtpt.h` and `tstring.h` dependencies of the DS
headers only; neither package activates its historical host services. Their
selection and per-file hashes are recorded
[here](../../../docs/etc/evidence/historical-audits/documentation-archive/20260910/strict-topology/etc/operations/m0-t290-s5-public-internal-declaration-cohort-selection-001.md.txt)
and
[here](../../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/operations/ledgers/m0-t290-s5-public-internal-declaration-cohort-manifest-001.tsv).

T290 S5 selected the complete byte-exact OpenNT
`public/internal/ds/inc` declaration package under
`source/public/internal/ds/inc`. This preserves the historical declaration
cohort required by the original Redirector NetAPI source without importing a
Lanman implementation, server, RPC service, or Redirector route. The
package-selection record and per-file source/hash manifest are
[here](../../../docs/etc/evidence/historical-audits/documentation-archive/20260910/strict-topology/etc/operations/m0-t290-s5-ds-declaration-package-selection-001.md.txt)
and
[here](../../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/operations/ledgers/m0-t290-s5-ds-declaration-package-manifest-001.tsv).

## Divergence register

| ID | Original purpose | Reason | Implementation | Files |
| --- | --- | --- | --- | --- |
| OPENNT-ABI-001 | `vdmapi.h` declares the original `VDMINFO` structure and Base VDM client API. | The original declaration carrier has no include guard, but the selected broker and Base VDM adapter both legitimately include it in one modern translation unit. | Add only an outer preprocessor guard. All original declarations, layout, constants and API names remain unchanged. | `source/public/internal/base/inc/vdmapi.h` |
