# T495 S14 P6 C-VID templates

The owner selected Small with template generation included. The baseline is
c3939c6df. The 31 sevid units and sinit011 through sinit013 have one maintained
adapted source under src/mvdm-templates/new/cvidc. The original tree is an
independent XP witness. The common CMake renderer expands the frame, enter,
clear and leave fragments. Rule bodies retain the seven partial-read clears
and twelve CHAIN4 selections from P5. No host algorithm, guest, SoftPC tree,
XP tree, runtime switch or external source dependency was added.

The worker configures its generated/cvidc directory before reading the sinit
metadata. The originals in the old source directory were removed and ignored.
The five other C sources remain tracked. The dedicated round-trip tests use
the [P5 records](t495-s14-p5-result.json) to verify 34 XP blob IDs and 34
post-image SHA-256 values. Staged templates are covered by the native x86
C-VID vector fixture. A failed fixture or unrelated case cannot cover them.

## Non-guest census

The XP pin remains a2f6d7c93aa4f11efc51147566d5961c59a8ef89. All 3164
original blob IDs matched the P2 census. Outside the 34 units the only
post-P2 hash changes are the four already recorded in P3/P4. The P5
expanded comparison therefore still describes all 1418 non-guest sources
and the 1746 unchanged guest files. No exclusions changed. Removing 34
differing C paths leaves 1384 physical non-guest mirrors. Add the union
of 38 template paths, 26 identical and 12 different. The new-only clear
fragment counts as an addition. This is a representation change, with no
edit-only delta in the expanded C units.

| Measure | P5 expanded | P6 templates | Change |
| --- | ---: | ---: | ---: |
| Compared paths | 1418 | 1422 | +4 |
| Byte-identical | 857 | 883 | +26 |
| Identical after exclusions | 1054 | 1080 | +26 |
| Different after exclusions | 364 | 342 | -22 |
| Remaining points | 5400 | 3253 | -2147 |
| Remaining changed lines | 37404 | 34204 | -3200 |
| Raw intervals | 11635 | 9488 | -2147 |
| Raw changed lines | 160734 | 157534 | -3200 |

The subset moves from 2229 points (+1180/-2208) to 82 (+95/-93).
SequenceMatcher with autojunk disabled compared lines including terminators.
Git zero-context diff without rename detection independently agrees on
the template totals. Count the templates once, never both representations.

## Small delivery

Both caches started with the 34 verified outputs removed. tools/build.cmd
rebuilt the default package with 34 generated object builds in cached.log.
SPC386 regenerated during CPU unit preparation. All 68 output hashes match
P5 and every object is at least as recent as its generated input. The first
publication checks stopped on a process name and the case-sensitive staging
path. The process belonged to an isolated O:/tmp runtime. With both actual
destinations idle and the actual SYSTEM32 spelling, publication succeeded.
No other session was terminated.
Package 885D814D-7696-4733-A37E-7C062A888604 matched 13 component hashes
and both manifests at each of assets/release and O:/WINNT/system32 after
testing. The first 877-run checkpoint started before the template paths
were indexed. Registering their device witness and adding a negative test
required a fresh full unit checkpoint on the same package. The final
[receipt](t495-s14-p6-result.json) records 878 passes and 198 outside
the unit selection. No integration tests are claimed for this package.
