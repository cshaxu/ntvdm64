# G011-G013 original guest source preparation

This preparation was subsequently delivered by
[P11](g011-g013.md). The pending statements below describe the original
preparation checkpoint; P11 records the completed runtime reconciliation.

T485 S16; preparation only, not delivered batches. Reference is local
winxpscodes Git object a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
All restored files use cat-file blob bytes, including EOF and line endings.
No original guest image was rebuilt or modified. The runtime10 package
remained frozen throughout its ongoing Full run.

| Batch | Original files retained/relocated | Old files retired | Retained diff against old baseline | Final diff against XP |
| --- | ---: | ---: | --- | --- |
| G011 LOADFIX | 2 | 4 | 1 point / 70 lines | 0 / 0 |
| G012 MEM | 16 | 15 | 9 points / 5550 lines | 0 / 0 |
| G013 NLSFUNC | 8 | 7 | 1 point / 114 lines | 0 / 0 |

Per-file paths, original blob identities, pre-edit hashes and final hashes:
[G011](g011-sources.json), [G012](g012-sources.json),
[G013](g013-sources.json). Local three-way evidence is retained under
build/t485-s16/g011 through g013. Original makefiles move to makefile.sub;
message templates use the original usa subdirectory. Retired entries are
XP-absent generated objects, executables, message products and obsolete
build files, not omitted live algorithms. The source review retains XP
LOADFIX bilingual paths, MEM memory classification and all original NLSFUNC
code. There are no added exclusions, shim algorithms or local guest changes.

## Runtime reconciliation still required

LOADFIX.COM in winnt.zip equals the approved SP3 original:
8e62654a49bd88c784c53f25e9fba13c641624d6a02214385115f66ccf1ecfdb.
MEM.EXE in the archive is still c4582b1e0738f3aaf89e17de0f940caa7e4b3d77a21fccd6ff91b7e075bdf6eb;
the SP3 replacement is a80dbaa332171e734b4c505c4d81f4d2fc9bed538991c20f69ccf308489a893a.
NLSFUNC.EXE is absent; its original has been extracted from the approved
SP3 Professional ISO into build/t485-s16/g013/sp3. Exact receipt is
build/t485-s16/next-runtime-identities.json.

After runtime10 verification, reconcile these members, publish and verify
changed binaries. Existing Full results for old MEM cannot qualify new MEM.
These source preparations grant no delivery completion credit. Non-guest
mirror source remains unchanged; its census delta is zero.
