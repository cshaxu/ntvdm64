# M0 T497 S2 closure

Compat is the second of sixteen components in group one. The
[closing audit](../etc/evidence/t497-s2-p13.md) and its
[measurements](../etc/evidence/t497-s2-p13-result.json) cover the S1 P6 to
S2 P13 interval, including the combined final delivery under the revised
30-file rule. Full 37/37. No change to mirror, NXVM or addon code.

- [P1](../etc/evidence/t497-s2-p1.md) removed the base stream pair.
  [P2](../etc/evidence/t497-s2-p2.md) removed frame allocation and cell
  divisions. [P3](../etc/evidence/t497-s2-p3.md) consolidated bitmap and
  transfer state. [P4](../etc/evidence/t497-s2-p4.md) eliminated 50 tile
  copies and 16,000 scratch bytes in the measured case.
- [P5](../etc/evidence/t497-s2-p5.md) covered keyboard input.
  [P6](../etc/evidence/t497-s2-p6.md) reduced translations from 32 to 8
  in the CPU case. [P7](../etc/evidence/t497-s2-p7.md) reviewed lease
  and drive ownership. [P8](../etc/evidence/t497-s2-p8.md) and
  [P9](../etc/evidence/t497-s2-p9.md) simplified file and path work.
- [P10](../etc/evidence/t497-s2-p10.md), [P11](../etc/evidence/t497-s2-p11.md)
  and [P12](../etc/evidence/t497-s2-p12.md) consolidated 22 repeated
  implementations across 23 tables. Removed redundant checks of 199
  fixed fields and one 13-entry FNID loop. Keep null and conflict checks.

Relative to 56d5504385, 65 production files +563/-1412, net -849.
Two files retired, one private immutable binding header added. Matched
function estimates decline in 52 cases and increase in nine. Name counts
include renames (31 removed, ten added). Functions 702 to 681, total
complexity 5155 to 4652, peak 100 to 89. In 44 test files +756/-588,
net +168, eight down and 25 up, three retired and eight added. Functions
491 to 496, total 5491 to 5561, peak 534 to 381. Test CMake +2/-1.
The 13 binaries together lose 4096 disk bytes and 8192 image bytes.
Virtual text, read-only and data sizes fall by 3120, 56 and 32 bytes.
These do not measure resident memory or application latency.

Retain menu postorder allocation and rollback, the graph capture retry
on concurrent changes and borrowed scope pinning before relinking.
The shared fixture pass should revisit high test complexity. S3 follows
with frontend-base. T497 stays open.
