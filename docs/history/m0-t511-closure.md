# M0 T511 closure

The owner accepted S8 and closed T511 after 018aad2ab. The approved
scope was to reduce repeated WOW window state, paths and computation
and to investigate first-open latency using actual released applications.
No follow-on task is admitted here.

## S8 Closure Record

[Attribution and pixel measurements](../etc/evidence/t511-s8.md) separate
early input from settled SOL first open. The higher S7 median did not
reproduce consistently. In six instrumented runs, 6044 pixel operations
spent 140.33 of 141.27 ms per startup inside host GDI. All settled runs
finished these operations before the command. The trace contradicts
simple pixel caching. Preserve native GDI and the XP call path.
This bounds the measured thunk region only. No general latency gain,
precise driver attribution or long-term leak guarantee is claimed.

The owner accepted native WINMINE sizing and frame appearance. Retain
the [historical sizing finding](../etc/evidence/m0-t478-s44-window-sizing.md).
The owner's XP screenshot also shows a narrower margin. No forced width,
reimplemented frame or special guest rule was added.

## Delivery and cleanup

Reuse [t511s6a](../etc/evidence/t511-s6.md) at 940908c69. All four
production checkpoints passed Large from B. The final one passed 47/47
and 705 unit runs. The release manifest SHA256 is
FA31235245A77E552ED17E175B559C61BE854F7FA7D91874338170189156D399.
All 13 images in assets/release and O:/WINNT/system32 matched again at
closure. No src or asset changes since S6. Later test and build changes
cover separate observers, excluded diagnostic targets and isolated
diagnostic staging. Their S7 and S8 targeted checks are recorded below
and above. The normal application build and Full inputs remain covered.

B decreased from 12557 to 12374 lines. C1 stayed at 436. The joint count
fell by 183 to 12810. Source decreased by 199 lines including 16 private
ordinal rows. Mirror differences remained C1 zero, C2 7173 and new templates 281.

T511-owned staging and temporary results were cleared. Repository-wide
Clear-BuildOutput --check-residual still reports 113 pre-existing entries
(1264656513 bytes). All their root creation dates predate T511 S1.
The [retained inventory](../etc/evidence/t511-retained.csv) records the
paths and sizes. Ownership is unverified outside T511. These entries
include prior investigations, patches and delivery records. Preserve them
until their owners can establish safe disposal. No clean global pass claimed.

## S7 Closure Record

[Final replay](../etc/evidence/t511-s7.md) covers both releases, focus,
resource counts and higher median SOL first-open time. No general speedup claimed.
t511s6a Large 47/47, dual hashes verified. B 12374, C1 436, joint 12810.

## S6 Closure Record

[T511 S6 results](../etc/evidence/t511-s6.md). Bounded dispatch work.

## S5 Closure Record

[T511 S5 results](../etc/evidence/t511-s5.md). Native EDIT synchronization.

## S4 Closure Record

[T511 S4 results](../etc/evidence/t511-s4.md). Scoped callback storage.

## S3 Closure Record

[T511 S3 results](../etc/evidence/t511-s3.md). Short-handle identity only.

## S2 Closure Record

[T511 S2 results](../etc/evidence/t511-s2.md). Release baseline and isolated replay passed.

## S1 Closure Record

[T511 S1 results](../etc/evidence/t511-s1.md). Owner accepted the audit at 83849e6d9.

## Historical proposal

### WOW window refresh and publication efficiency

The owner requested a new review because the previous result was
unsatisfactory. This proposal is archived with the completed review.

### Direction at admission

After [Current](../states/CURRENT.md) admits this candidate, pause and wait
for the owner's specific review and repair instructions for this task.
Do not begin the audit, experiments or implementation until those instructions
arrive. Record the directed scope and acceptance criteria in the active packet.

### Prior evidence

The earlier pass reduced per-capture work. Neither capture-count target was met and no uniform latency gain was established.
Keep the [T503 closure](../history/m0-t503-closure.md) and
[measurements](../etc/evidence/t503-window-refresh.md) as historical context.
Previous plans, decisions and thresholds do not define this review.
