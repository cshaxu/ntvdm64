# M0 T500 final closure

## S23 Closure Record

The owner accepted S23 and closed T500 on 2026-12-18. This supersedes the
[initial closure](m0-t500-closure.md) and [S12 deferral](m0-t500-s12-closure.md).
The [storage review](../etc/evidence/t500-s23.md) records individual
decisions, withdrawn alternatives, installation updates and tests.

The released worker no longer exports 313, 314, 317, 318, 319, 320 or
322. Keep those slots vacant. Three addon VDDs resolve 21 worker names
counted by caller, 15 distinct. Thirteen appear in XP ntvdm.src. WOW32
also imports the two existing OEM entries at ordinals 1 and 5.
No new addon exception. The [B2 contract](m0-t500-s14-closure.md)
and MLTITASK ownership remain bounded. INSIGNIA uses the original NIDDB
path. Generic mapped DOS drives and the SP3 REDIR interrupt pairing have
independent consumers. The review of all 14 published drivers was static,
not a runtime test of every driver on every guest.

## Delivery and limits

Reuse f7b31ed77, delivery t500-s23-r19. No later source, build, test
or release changes. Verified the release manifest SHA256
998858F3D7E031B8F007C12DAA86902A1729DE42311F98AE6203C70F1F8B8CC0 and
13 host pairs in assets/release and O:/WINNT. [Large](../etc/evidence/t500-s23.md#p19-verification)
passed 38/38, 1089 selected runs, 216 outside selection. Two initial guest
copy metadata failures remain documented. Independent copies passed.
Guest API witnesses do not establish clean Windows shutdown.

The [mapping audit](../etc/evidence/t500-s23.md#p14-accounting) found
32 overlapping review points across 14 files. Non-guest inventory after
exclusions 3097 points / 33162 lines. Guest 1746 byte-identical files.
No code change at closure. Preserve the [S19 isolation evidence](../etc/evidence/t500-s19.md),
[S21 fault boundaries](../etc/evidence/t500-s21.md) and the
[S18 audio findings](m0-t500-s18-closure.md) for subsequent work.

## Cleanup

Removed the identified T500 scratch outputs and retired delivery runs.
Global --check-residual still reports 17 shared or unattributed entries.
Preserved dem-jft-review.patch, J18, me-stage1-1214, me-stage2-1214,
power9x-results, private-drives, reboot9x-errorlevel, reboot9x-results,
s17-handoff, s17p5-audit, t495-s17-p139-nxvm, t495-s17-p96-joint,
t496-s12-p1, t496-s8, t496-s9, temp and volme under build.
