# S23 P70 addon layout and release audit

[Source, binary and prior-runtime proof](s23-addon-layout-review.json).
This owner-directed consolidation is delivered with P70. It is outside the
XP mirror census and adds zero mirror differences.

## Complete change scope

- grp/hash/ini/lnk/pif/szdd move to tools-exe; patch30/patch31/patch95/path31/path95
  move to patches. All eleven C algorithms are byte-identical except the two
  necessary common-header relative include adjustments in patch95/path95.
- Ten BUILD.CMD wrappers gain one parent-directory traversal, matching their
  new depth. The producer, stable cache and output artifact names remain the same.
- Protected mouse30 source and image remain byte-identical. Real-mode mouse101
  selects the former MOUSE203 container/prologs, eliminating conditional
  container variants and the separate MOUSE203 target, image and manifest row.
  Actual MOUSE101 bytes exactly match the formerly published MOUSE203 image.
- The five driver and eleven utility manifest entries all resolve to present
  source/output files and match SHA256. For all eleven native utilities, the
  only binary differences from HEAD are COFF/debug-directory timestamp bytes;
  executable code/data is unchanged. The audit records exact byte offsets.
- CMake source selection, receipts, probe include paths and publication paths
  now use the new owners. No old source directory remains a live build input.
- Win2.03 and Win3.0 real-mode/graphical-Setup consumers now use MOUSE101;
  Win3.0 protected-mode, Win3.1 and Win95 retain MOUSE30. APPLY, SETUP,
  generated WIN.CMD and failure cleanup lists were checked together.
  Consumers continue to take materials only from assets/release.
- Updated the existing Win3.0 patch provenance link to its relocated source.
- Fixed a missed dynamic reference in the shared Win1.01/2.03 package test:
  its expected image was still MOUSE$Version.DRV. Both now verify MOUSE101.
  Fixed accidental UTF-8 mojibake in the Win3.0 README and restored INI to the
  addon component table. Historical evidence is not rewritten as a new run.

## Runtime evidence boundaries

The prior Win1.01 test recorded original Setup completion, embedded WIN100
installation, mouse movement, File/Special menu clicks and normal Windows
exit0 for the exact new MOUSE101 image. Its Setup returned1, not0. The proof
retains that original host hash and limitation: private-desktop input sink,
not physical RDP input or full application regression. This is corroborating
driver evidence, not a P70 host runtime pass.

The current batch separately validates publication preflight rejection,
real/protected driver structure and build receipts, PIF/HASH, SZDD, Win1.01/2.03
CMD profiles/recovery, four real media APPLY/UNAPPLY roundtrips, and Win95
APPLY/UNAPPLY on an owned minimal installation copy. These package checks do
not claim actual graphical Setup or Windows desktop execution.
P70 final-package Product8/8 and all listed addon checks passed.
[Final receipt](s23-p70-result.json) records exact scope and retry history.
Original guest source/media archive are unchanged.
