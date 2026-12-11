# M0 T495 S13 closure: native command guest codepage

Owner approved main-tree repair and Medium delivery. Baseline21c171e43.
The blanket SBCS-only Compat boundary prevented native command admission on
Win95's actual DBCS page. Two existing Compat owners now convert byte cells
using the real codepage and preserve Console occupancy and transaction rollback.
Original guest, mirror components and lib-nxvm are unchanged: mirror delta0/0.

Cached full build succeeds; package5FBE4894-5958-43D8-8446-6F360DCEF901 is dual
published with26 equal hashes. Complete units866/866 cover both CPU profiles;
real Console publication656 assertions and Win95/Win31 DIR, VER, native EDIT
startup/display/return pass. Win95 also accepts input inside its EDIT window.
Full is intentionally omitted under the explicit Medium override.

[Evidence](../etc/evidence/t495-s13-guest-codepage.md) records the failed first
candidate, final correction, exact input identities, screenshots and limits.
Existing single-cell replacement glyph behavior remains; this does not claim
all Unicode fonts or IMEs. Owned copied runtimes are removed. T495 stays open;
this S closes upon successful commit/push of the verified batch.
