# M0 T495 closure

The owner closed T495 on 2026-12-15 after S17 P192. The final audit
checked main 395b927e1b. This documentation delivery changes no binaries.

## Accepted scope

- [S1 to S4](../proposals/proposal-ntvdm-486-profile-001.md) established
  the selectable 486 profile, tested both instruction and build behavior
  and delivered the original integration baseline.
- [S5](m0-t495-s5-closure.md), [S6](m0-t495-s6-closure.md) and
  [S7](m0-t495-s7-closure.md) delivered the scoped NLS, setup and disk work.
  The owner narrowed S5. [S8](m0-t495-s8-closure.md) later verified Win98
  first login, a fresh worker, Start and Restart on an installed copy.
  [S9](m0-t495-s9-closure.md) covers boot artwork. This evidence does not
  establish a clean install from every medium on the final package.
- [S10](m0-t495-s10-closure.md) made 486 the default with explicit 386
  control. [S11](m0-t495-s11-closure.md), [S12](m0-t495-s12-closure.md)
  and [S13](m0-t495-s13-closure.md) cover C-VID storage, TSS switching
  and command code pages.
- [S14](m0-t495-s14-closure.md), [S15](m0-t495-s15-closure.md),
  [S16](m0-t495-s16-closure.md) and [S17](m0-t495-s17-closure.md)
  cover mirror compression, restoration and the final necessity review.
  After the alignment correction, 238 files contain 1582 effective groups
  and 7274 changed lines. No functional decision remains pending.

## Acceptance

[Final package](../etc/evidence/t495-s17-p192-result.json) at 8a938dfa51,
43055BE0-A90F-4042-AFBE-1B0967EC81D2. Rechecked all 30 publication hashes.
1079 unit runs including both profiles. Full passed 33 gates initially and
four in same-package continuations, 37 distinct passes. The WOW broker
collision was identified. The FATCMP95 exit timeout remains unexplained.
No production change followed this acceptance before closure.

## Retained local materials

The repository-wide Clear-BuildOutput --check-residual check returned
11 non-cache roots under build. Record this as an outstanding housekeeping
exception. No blanket deletion of earlier handoffs or other tasks' inputs.
Sizes in bytes at review:

| Roots | Bytes in listed order | Retention boundary |
|---|---|---|
| s17-handoff, s17p5-audit, t495-s17-p96-joint | 12387, 1462329, 543899 | Handoff patch, prior census and saved pre-existing edits |
| t495-s17-p139-nxvm | 347433945 | Explicitly preserved cross-session investigation |
| t496-s8, t496-s9, t496-s12-p1 | 56822251, 2535759, 156982602 | Separate T496 observations, saved inputs and configured test tree |
| me-stage1-1214, me-stage2-1214, volme | 97908472, 6660086998, 2419288469 | Other Me installation and experiment material without exclusive ownership |
| private-drives | 834936 | Shared fixture products across runs |

## Earlier status snapshots

The following entries are historical. Their open-task notes and temporary
publication restrictions have been superseded by the closure above.

**M0 T495 S17 P5 closed.** T495 and T496 remain open.
[Context reductions](../etc/evidence/t495-s17-p5.md) record one fewer
point, seven fewer retained lines and eight fewer ledger lines.
Dual publication 1679864F and 879 units passed. Small delivery only.

**M0 T495 S17 P4 audit closed.** T495 and T496 remain open.
[Deferred-point review](../etc/evidence/t495-s17-p4.md) covers all eight
sites. No mirror change or release. SAD production necessity and the
minimal diagnostic and validation contracts remain open for decisions.

**M0 T495 S17 P3 closed.** T495 and T496 remain open.
[Closure](../history/m0-t495-s17-closure.md) and
[P3 controls](../etc/evidence/t495-s17-p3.md) record 3461 ledger points
and 35569 lines, 879 unit runs and 36 Full gates. Dual publication
resumed with 69516950.

**M0 T495 S16 closed.** T496 S1 is closed. T496 and T495 remain open.
[Closure](../history/m0-t496-s1-closure.md) records the verified media
copies, 878 unit runs and 36 distinct Full gates. The
[Setup plan](../proposals/proposal-win95-setup-installation-001.md)
records the remaining S2–S4 acceptance work.

### T495 S16 Closure Record

[C-VID convergence](../history/m0-t495-s16-closure.md) records 3485
points and 35631 lines. The owner temporarily limits publication to
assets/release until explicitly lifted. Preserve the live user runtime.

### T495 S15 Closure Record

[XP residual review](../etc/evidence/t495-s15-xp.md) accounts for 3252
points and 34166 lines, down one point and 38 lines from P6.

### S14 Closure Record

[P6 template migration](../etc/evidence/t495-s14-p6-templates.md) closed at ee92789c2 with 3253 points and 34204 lines.

### S14 P2 Closure Record

[S14 closure](../history/m0-t495-s14-closure.md) covers both the original
[compression](../etc/evidence/t495-s14-mirror-compression.md) and the
[shared fixes and defensive cleanup](../etc/evidence/t495-s14-shared-defects.md).
Final package B8DA6AA1-199A-4DCF-954C-4FA391E26CCD is dual published with
26 matching hashes. Both CPU profiles passed the full 874-case unit checkpoint.
Full passed 36/36 through a documented three-gate continuation. Owned short
copies were cleaned. The reconciled non-error XP inventory is 5391 points
and 37383 lines.

### S13 Closure Record

[S13 closure](../history/m0-t495-s13-closure.md) and
[evidence](../etc/evidence/t495-s13-guest-codepage.md): owner-selected Medium,
package5FBE4894,26 hashes,866 units,656 presentation assertions and Win95/Win31
DIR/VER/EDIT return. Mirror delta0; original installations unchanged; owned copies
cleaned. Delivered separately in b54be4ae7; not part of S14.

### S12 Closure Record

[Closure](../history/m0-t495-s12-closure.md) and
[evidence](../etc/evidence/t495-s12-tss-interrupt.md): one-line full TSS ESP load
in c_intr.c; real INT matrix passes72 stack assertions on each CPU profile.
Complete units866/866; package0E250990 dual published with26 matching hashes.
Mirror increment+1 point/+2 lines. Owner explicitly selected Small: no integration
acceptance is claimed for this package. Original guest and installations unchanged.

### S11 Closure Record

[Closure](../history/m0-t495-s11-closure.md) and
[evidence](../etc/evidence/t495-s11-cvid-local-storage.md):34 C-VID rule files,
1062 heap lifetimes replaced by invocation-owned arrays; source+1096/-2124.
Both CPU profiles pass866 units; final-package Full36/36 passes through recorded
continuations. Package3A4EC1AC is dual published with26 matching hashes.
Actual Win95 GDI median11.42s to4.04s (256 colours),6.05s to2.58s (16 colours),
24 samples/eight natural exits. Cursor-masked rendered pixels agree. Device-only
and application results remain distinct; no host scanout claim. All owned copies
are removed; persistent caches remain. The owner-requested248-file follow-up
found only LF-to-CRLF drift and restored exact HEAD/upstream bytes; source and
package identity remain unchanged, with documentation-only supplementary delivery.

### S10 Closure Record

Closed; original scope, validation limits and delivery are retained in [Closure](../history/m0-t495-s10-closure.md); [evidence](../etc/evidence/t495-s10-default-cpu.md).

### S9 Closure Record

Closed; original scope, validation limits and delivery are retained in [Closure](../history/m0-t495-s9-closure.md); [evidence](../etc/evidence/t495-s9-winlogo.md).

### S8 Closure Record

Closed; original scope, validation limits and delivery are retained in [Closure](../history/m0-t495-s8-closure.md); [evidence](../etc/evidence/t495-s8-conagent.md).

### S7 Closure Record

Closed; original scope, validation limits and delivery are retained in [Closure](../history/m0-t495-s7-closure.md); [evidence](../etc/evidence/t495-s7-extended-dpb.md).

### S6 Closure Record

Closed; original scope, validation limits and delivery are retained in [Closure](../history/m0-t495-s6-closure.md); [delivery evidence](../etc/evidence/t495-s6-cmd-dependencies.md).

### S5 Closure Record

Closed; original scope, validation limits and delivery are retained in [Owner-scoped closure](../history/m0-t495-s5-closure.md); [NLS delivery](../etc/evidence/t495-s5-nls.md).

### S4 Closure Record

Closed; original scope, validation limits and delivery are retained in [S4](../etc/evidence/t495-s4-spc486-units.md).

### S3 Closure Record

Closed; original scope, validation limits and delivery are retained in [SPC486 delivery record](../etc/evidence/t495-s3-spc486-delivery.md); [Full integration receipt](../etc/evidence/t495-s3-spc486-full-verification.json).

### S2 Closure Record

Closed; original scope, validation limits and delivery are retained in [S2 units](../etc/evidence/t495-s2-spc486-unit-verification.md).

### S1 Closure Record

Closed; original scope, validation limits and delivery are retained in [S1](../etc/evidence/t495-s1-spc486-build.md); [S3 evidence](../etc/evidence/t494-s3-architecture-display-rtl.md); [T492 closure](../history/m0-t492-closure.md); [S10 provider audit](../etc/operations/t492-follow-on-plan.md#initial-provider-audit); [XP capability matrix and production footprint](../etc/evidence/t494-s1-inventory.md); [original host closure and exposed interfaces](../etc/evidence/t494-s1-core-closure.md); [completed research audit and candidate evidence](../etc/evidence/t494-s1-closure-audit.md); [source-component closure](../etc/evidence/t494-s1-source-closure.md); [S2 plan and delivery sequence](../etc/operations/t494-xp-mvdm-capability-and-footprint.md#s2-delivery-sequence); [removes the A-to-C1 image query dependency](../etc/evidence/t494-s2-delivery.md#p1-independent-native-image-error-conversion); [restores the C1 ANSI USER display owner](../etc/evidence/t494-s2-delivery.md#p2-original-ansi-user-display-owner); [gives the USER helper its C1 data symbol](../etc/evidence/t494-s2-delivery.md#p3-c1-user-shared-data-namespace); [relocates the C-only declaration assemblies](../etc/evidence/t494-s2-delivery.md#p4-c-only-declaration-assembly).
