# T513 host closure records

## S42 reconciliation

P1 asks what actually changed from admission b999a4e036 through S41
5043ea5a1d. This is a closure proposal. T513 remains open.
Use [the task sequence](../../proposals/proposal-layer-quality-architecture-002.md)
and [Current](../../states/CURRENT.md) for the individual review records.

### Comparable physical lines

Use git grep -I -c '^' on each revision under src, test and tools.
Exclude mvdm-guest and mvdm-templates/original. Sum tracked text by
component, including blank and comment lines. The source view below
uses CMakeLists.txt and the following case-insensitive extensions
including templates, interface, build and test sources.

```text
c h inc asm def cpp hpp idl acf rc in mjs js cmd bat ps1 cmake py s cc cxx rc2 mak vxd sh lua ts
```

| Scope | Admission | S41 | Change |
| --- | ---: | ---: | ---: |
| A lib-nxvm | 5880 | 6292 | +412 |
| A lib-win32 | 4383 | 3277 | -1106 |
| B compat | 12252 | 11437 | -815 |
| C1 non-mvdm | 356 | 271 | -85 |
| C2 mvdm-host | 354166 | 354160 | -6 |
| D common | 4566 | 1989 | -2577 |
| E frontend-base | 398 | 188 | -210 |
| E worker-base | 434 | 159 | -275 |
| F ntcon-exe | 4325 | 2557 | -1768 |
| F nthook-dll | 381 | 219 | -162 |
| F ntmon-exe | 666 | 340 | -326 |
| F ntsrv-exe | 9136 | 4011 | -5125 |
| F ntvdm-exe | 2967 | 1703 | -1264 |
| F ntvdmd-dll | 46 | 43 | -3 |
| F ntvwm-exe | 2202 | 1560 | -642 |
| F run16-exe | 947 | 200 | -747 |
| F vdmredir-dll | 21 | 21 | 0 |
| F vjoy-dll | 9 | 7 | -2 |
| F wow32-dll | 182 | 67 | -115 |
| A–F | 403317 | 388501 | -14816 |
| addon | 17091 | 16295 | -796 |
| mvdm-templates/new | 127332 | 127332 | 0 |
| src | 547740 | 532128 | -15612 |
| test | 190239 | 192325 | +2086 |
| tools | 18369 | 18132 | -237 |
| Three roots | 756348 | 742585 | -13763 |

Cross-check with all non-Markdown text, including inventories and manifests.
src 550266 to 534597, test 190691 to 192745, tools 20205 to 19968.
This wider net is -13852. Do not sum intermediate S savings or compare
the selected extension count directly with individual S-specific budgets.
For example C1 including all non-Markdown text was 436 to 271.

### Coverage and proposed exit

1. P2 reconcile the live dependency graph against [S1](t513-s1.md).
   Track each shared protocol and the owner of activation, completion,
   I/O, cancellation and release. Separate implementation rewrites,
   retained contracts, partial replacements, mirror and import work,
   and loader-only shells. S27 retained its approved launch function.
   S31 retained declarations and constants. S32 was a library sync.
   S38 transferred implementation and S39 transferred the remaining
   library rewrite. Neither transfer counts as a completed rebuild.
2. P3 reconcile the eight quality criteria and lifecycle boundaries.
   Only S9 and S10 touched the C1/C2 trees. [S9](t513-s9.md) records
   ordered subset 0/0 throughout. [S10](t513-s10.md) records C2 charged
   1311/5463 to 1310/5455, raw 8738/100862 to 8737/100854. No change
   under mvdm-templates/new. Identify any transferred complexity and
   compare actual scope with each numerical challenge.
3. P4 match evidence to final inputs. [S40](t513-s40.md) t513s40b
   covered 707 unit cases and 47 integration gates. The subsequent
   product, build and test changes are confined to MLTITASK, its
   fixture and addon build inputs. [S41](t513-s41.md) records 34 addon
   groups and live guest witnesses. P1 checked 13 host hashes each in
   assets/release and the installed system32 against the S40 manifest
   and all 14 released driver hashes against the S41 manifest. Preserve
   failed attempts and timing variability. No new Full for paperwork.
   Resolve actual uncovered changes under the applicable delivery rule.
4. P5 classify open findings by evidence. Distinguish confirmed defects,
   intermittent observations, unverified hypotheses and missed size
   targets. Reconcile S13, S27, S28, S31 and S34 timing or exit gaps,
   S35 PIF behavior, S40 fixes and S41 timing limits. Carry the exact
   evidence into the corresponding follow-up. A verified unassigned
   regression blocks an unconditional acceptance claim.
5. P6 present final acceptance scope, preserve the audit trail, validate
   governance, commit only reviewed documents, push and verify origin.
   Do not advance the queue without owner direction.

## S27 Closure Record

[S27](t513-s27.md) P2-P8 rebuilt NTVDM from an empty
source directory with one approved launch policy exception. 2838 to
1707 lines, challenge missed by 707. Project code down 1115 lines.
No C1 or C2 delta. Paired measurements passed 48 executions.
t513s27b from-B Large passed 47/47 cumulatively. Win95 exit and Win98
audio required separate supplements. Neither intermittent cause is
resolved. Repository release verified, installed NTVDM occupied.
Owner closed S27 at 2028b3b147, synchronized with origin/main. T513 remains open.

## S26 Closure Record

[S26](t513-s26.md) P9–P12 rebuilt the service behind
existing declarations and moved snapshot ordering outside the lock.
7196 to 4017 lines, no mirror delta. The 3000-line challenge remains
unmet. Both t513s26i and final t513s26j passed 46/46 from-F Large.
Final Full took 314604 ms. Both destinations verified. T513 remains
open. Owner closed S26 at 8fcf219c25, synchronized with origin/main.
No product, build or test inputs changed after the final Full.

## S25 Closure Record

[S25](t513-s25.md) closed with shared management connection
setup and caller-owned lifetimes. NTHook reached 227 lines from 320.
The 100-line challenge was missed. Final from-D Large passed 46/46
in 336563 ms with both destinations verified.

## S24 Closure Record

[S24](t513-s24.md) closed at c0e47408b2. WOW32 F source
and header 189 to 67. Large 46/46 and dual release verified.

## S23 Closure Record

[S23](t513-s23.md) closed at 39c2ec27f0. VJOY_GAMEPORT_PASS, zero F runtime glue.

## S22 Closure Record

[S22](t513-s22.md) closed at ed7b42c625. One x86 loader ABI conversion, unchanged verified S21 product.

## S21 Closure Record

[S21](t513-s21.md) closed at 67a3649a06. Launcher 928 to 740, 46/46 in 294314 ms, both publications.

## S20 Closure Record

[S20](t513-s20.md) closed at a4a49b1678. Native command ownership, 2180 lines. Large 46/46 and both releases verified.

## S19 Closure Record

[S19](t513-s19.md) closed at 074622a766 with zero F runtime glue. S18 ntvdmd-live passed.

## S18 Closure Record

[S18](t513-s18.md) closed session and activation rebuild at f6226d35eb. 2843 lines. Large 46/46, both release sites verified.

## S17 Closure Record

[S17](t513-s17.md) closed service boundary round at 276dbce8ce, 8400 lines. Large 46/46 and both releases verified. Existing scheduler and lifecycle remain.

## S16 Closure Record

[S16](t513-s16.md) closed at 8d632e8401. Single-frame NTMON 654 to 475 lines, Large 46/46 and both releases verified.

## S15 Closure Record

[S15](t513-s15.md) closed at e921f22fa1. Both sites, t513s15a F Large 46/46 and 95 unit executions, both CMD chains. 381 to 320 lines.

## S14 Closure Record

[S14](t513-s14.md) closed at e97b3d5cbc after t513s14i, 47/47, 905 unit runs and both publications. NTCON 4166 to 2546, total -1449.

## S13 Closure Record

Owner accepted [S13](t513-s13.md) at 1f33e3f8c0.
Worker-base 240 to 159, 59 above the challenge. Production -120.
Combined worker and path changes +522 after P6-P10 removed 102 lines.
t513s13e and t513s13f both passed 47/47 gates, 904 unit executions and
dual publication checks. First Win30 surface miss remains unexplained.

## S12 Closure Record

Owner accepted [S12](t513-s12.md) at 00cb60046d.
Frontend-base fell from 200 to 188 lines, 88 above the challenge.
Production fell by 150 lines and the project by 58 including tests and tools.
From-A Large t513s12g passed 808 unit executions and 47/47 gates.
The final wall sample was +1.95%. Follow-up t513s12h verified both
destinations against the accepted manifest. No mirror changes.

## S11 Closure Record

Owner accepted [P11](t513-s11.md) at 1976b58ffe.
Common 4378 to 1719 lines, missing the 1000-line challenge by 719.
P11 production -520 lines, project -512 with tests. From-D Large
t513s11y passed 114 unit executions and 46/46 gates. Dual release verified.
The planned S44 lib-win32 rebuild remains after add-on reviews.

## S10 Closure Record

[S10 evidence](t513-s10.md) records C2 1,310 / 5,455, C1 0 / 0,
87 fewer production lines and from-B Large t513s10c, 47/47 after same-package retry.

## S9 Closure Record

[S9 evidence](t513-s9.md) against da5a592fea.
C1 436 to 271 lines, six XP ordered subsets and no charged differences.
B and C2 unchanged. Production -170 and project code -163.
From-C1 t513s9b Large passed 46/46 with 562 unit executions.
SDK resources and both release locations verified.

## S8 Closure Record

P12 closed against 5679135c59. The x86 host execution-level fix and
permanent PE checks passed from-A Large t513s8f on the first attempt.
47/47 gates and 806 unit executions, both release locations verified.
No production source or mirror changes. See S8 evidence below.

[S8 evidence and disposition](t513-s8.md) against d4ae31a82.
B 12221 to 12072, production -154, project code -153. No mirror changes.
From-B t513s8d Large passed 47/47 with 704 unit executions after scoped
audio retry. Both releases verified. First misses remain recorded.
Reopening P8-P11 at e53566d32e closed with protocol 69 and one grid
snapshot per resize sequence. Production -83, project code -163 in this
round, B 12118. No mirror edits. From-B t513s8e Large 47/47 first pass,
704 unit executions, both releases verified. See S8 evidence for paired
EDIT measurements and attribution limits.

## S7 Closure Record

[S7](t513-s7.md) closed at d4ae31a82. Both from-A Large
deliveries passed 47/47. Reopening t513s7h reduced production by 299 lines
and project code by 10. Both release locations verified.

## S6 Closure Record

[S6 evidence and supplemental audit](t513-s6.md).
P1 2909ed226, From-F t513s6a Large 46/46 plus native presentation and text handoff.
P2 a55c594be corrected both recorded audit failures.
P3 resolved the WOW header finding, 83 sources and nine negative controls passed.
From-B t513s6p3a Large 47/47, both publication destinations verified.

## S5 Closure Record

[S5 evidence](t513-s5.md) at cf62f00d5. Large 46/46 on t513s5a.

## S4 Closure Record

[S4 evidence](t513-s4.md) at dcc67fdda. Large 47/47 on t513s4a after scoped retry.

## S3 Closure Record

[S3 evidence](t513-s3.md) at c73bf9821. Large 46/46 on t513s3a.

## S2 Closure Record

[S2 evidence](t513-s2.md) at cffc2d75e. Large 46/46 on t513s2c.

## S1 Closure Record

[Ownership audit](t513-s1.md) accepted at d95b6e0e2. All 13 image inputs matched.
