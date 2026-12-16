# T499 S8 independent RAM transfer review

Research-only admission and closure on main a90eb67ab by owner request.
[Review plan](../operations/t499-mirror-reviews.md). No product inputs
changed. The separate [SoftPC handoff](../operations/t499-softpc-chain2.md)
addresses the S7 decision. No work was sent to the peer.

## S7 audit

Recomputed the per-mode minima, medians and maxima from all eight
process samples per variant and profile in the [S7 data](t499-s7-results.json).
Checked all 16 uninstrumented MIX readbacks and eight GOR sums.
Exclude 386tt Win31 and 386tc, 386xx and 386ac TXT failures.
The refreshed 386rf and 486tc probes confirm both positive controls
at five million hits per exit. Both measured zero at either exit for
TXT, SCR, GOR and Win31. The separate 120-frame EGA case was 486 only.
The [S7 decision](t499-s7-chain2.md) stands. Neither local jump is
justified. No change in peer templates through bb82a0f8.

## S8 source and consumers

Compare the tracked base/ccpu386/ccpusas4.c in each project using
git rev-parse revision:path and git diff revision -- path.
NTVDM64 aff24b38a blob 93367c375fe2c5e74671d00a8b12830ca573620c and
SoftPC eace188c blob dabc0781f99b4132ed1ce88ebbb0cc7b7b0a1b58
remain unchanged at the reviewed heads a90eb67ab and bb82a0f8.

* Keep NTVDM64 X01101, including the incremental 21 lines, at the
  shared guest transfer boundary. An invalid range must fail before
  any destination write. The lease buffer is independent of guest
  RAM. Both direct copies in demgset.c use local host storage.
  Preserve preflight, page translation with CPL and V86, wrap masking,
  physical backing, and SAS fallback for ROM and video. The [S4 tests](t499-s4-transfer.md)
  cover nonadjacent pages, denied mappings, ROM and a 4097-byte short
  read into 8192 bytes with the suffix preserved.
* Keep SoftPC T106 S3 at the linear SAS boundary. Its disk BIOS moves
  data between the guest and a transfer buffer. A translation failure
  must retain the original per-byte fault behavior. Guest-backed
  buffers can overlap, so the page copy is limited to external buffers.
  The peer reports 160 access cases and six ROM cases per profile,
  remapping, denied accesses, A20 overlap and video coverage.
  This project did not rerun those peer tests.
* No second copy loop in NTVDM64. Its worker map contains diskbios.obj,
  but host/src/nt_fdisk.c lines 164 and 170 return zero for disk reads
  and writes. In diskbios.c a failed read precedes the linear store.
  Writes may stage bytes before failure. Neither supplies the successful
  image backend measured by SoftPC. Other linear SAS callers include
  display streams, ROM and mouse register data. No measured hot path
  there warrants importing five more differences. [S5](t499-s5-consumers.md)
  separately tests the mapped disk provider. Reopen on a measured
  active caller or new aliasing contract.

## Recalculation and limits

Recompute medians per column from S4 and the read-only SoftPC
docs/etc/evidence/softpc/m9-t106-s3-sas.md at eace188c.
Sum acquire and release within each trial before taking the median.

| Measurement | Before | After |
| --- | ---: | ---: |
| NTVDM64 DOS 4096 reads of 4096 bytes, guest ms | 440 | 110 |
| Matched DEM ms | 418.966 | 31.445 |
| Matched lease cost ms | 381.046 | 3.955 |
| SoftPC Me 16 MiB image copy s | 7.5086 | 6.0417 |
| Through readback s | 11.2163 | 9.4522 |
| SoftPC shell s | 33.1913 | 32.5562 |
| Explorer folder s | 8.1902 | 8.3420 |

Three of four large image pairs improved, with one 0.84 s reversal.
Shell and folder split two each way. Keep the bulk copy changes.
No general startup gain or cross-project throughput comparison.
No fresh benchmark, peer DOS sequential A/B, or Win95/98 Setup file
copy A/B. The S5 Setup cases end at welcome, not a completed install.
These gaps limit extrapolation. No decision relies on Setup speed.

## Delivery and review

Distinct buffer owners and fault behavior justify the two placements.
No new dispatch, defensive code, file moves or size changes in S7/S8.
Measured effects and limits above. The [S6 host receipt](t499-s6-results.json)
records Full 38/38 with the 1076-run unit selection. Only documents
changed since 2992a3131. Rechecked its manifest SHA-256 against S7,
assets/release and O:/WINNT/product-system32-manifest.json and all
26 binary hashes. Reuse the unchanged runtime evidence for both
research closures. No fresh Full, build, publication or guest changes
in this closure audit. No production acceptance claim for peer code.
