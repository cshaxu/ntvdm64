# T490 S7 P2 cursor optimization rollback

Owner reports insertion cursor disappearing after guest mouse movement with
P1. P1's audit established normal exit restoration, not invisibility of BIOS
state changes to guest mouse/display consumers. INT10 AH01 CX2000 changes
observable guest cursor state. The precise persistent-disappearance chain
has not been dynamically demonstrated; do not claim a proven mouse-hook cause.

Remove the entire optional 13-line P1 optimization rather than adding forced
visibility or another cursor state cache. ntvdm64.asm is byte-identical to
7fe229cf9. Existing apply of requested cursor position/shape remains intact.
Canonical cached addon build and publication returned0. Source hash and
release hash are recorded below. No tests run under the owner's preceding
explicit no-test instruction. This is a bounded regression rollback, not a
claim of newly verified runtime correctness or performance improvement.

Release SHA256: A2D689BAD411B09AF02B8D8BB0DCEF7F0217BFA23BD1E4A3203758249D8665BB.
Published and hash-checked assets/release plus W30/PATCH, W31/PATCH,
WINDOWS/PATCH and W31o/PATCH. Installed prior copies and publication receipt:
build/t490-s7/rollback-installed. Logs: rollback-build.log,
rollback-publish.log, rollback.exit=0 under build/t490-s7.
No mirror/host/original guest changes; mirror delta0. Restart guest to load.
User runtime reacceptance is outstanding; P1 is superseded, not accepted.
