# T510 S16 production adoption

S16 reopened at 5644654d3. The [isolated tests](t510-s16.md) predate
production adoption. The [S17 proposal](../../proposals/proposal-compat-non-mvdm-reduction-002.md)
permits component growth within a non-growing project total in S17 only.
S17 is on hold.

## Source custody

Verified all 527 files in build/t510-s16-switch/baseline/src against
baseline.json before and after switching. Manifest SHA256
764d46355592bf03212d9cf8d6375b8d08e5f710ee00ce4b13da66bd295d8210.
The temporary backup has no build role. Production started from the
283 files of s16reg3-s16srv/sources.zip, SHA256
85e7931c543978371c9c2718b793fbc8d0defe9ed33e751eb9fa417d05ec84f9,
then received fixes from reattaching real consumer tests.

## First unit run census

Counting all non-Markdown files with bytes.splitlines(), including
resource data, B went from 376 files / 32093 lines to 286 / 12902.
C1 went from 149 / 24145 to 5 / 288. Total 56238 to 13190. This
intermediate measurement differs from a code-only count.

inventory-host-mirror-diffs.mjs in build/t510-s16-switch/mirror1
found zero unresolved mappings. C1 fell from 169 points / 733 lines
to 3 / 3. Two include forwarders and one pre-existing common.ver line
remain. C2 stayed at 2723 / 7173. Its 1039 files include 621 byte
matches, 774 matches after exclusions and 265 differing files. All
1746 guest files match byte for byte.

## Verification in progress

The host linked. W9XLFN failed extracting declarations from retired
headers, then passed its separate rebuild with the current headers.
The WOW registration audit verified 25 inputs, 20 outputs and 05010000.
The changed CRT test requires from-A. The t510s16ut2 small run passed
87 CTests per architecture and 34 addon cases, then stopped preparing
native-host on missing server_resources.obj. No release claimed.

## Consumer reattachment

The rebuilt runtime held a shared clock mapping after shutdown. Stop the
timer and drain callbacks before unmapping and freeing its backing page.
Reject unbinding during a native callout and enforce LIFO return. Test
production initiation, retry identity, task ownership, unfiltered posted
message and quit order, nested cross-thread sends, early reply, exception,
timeout and receiver exit. The native task run lt4 passed 174 checks.
lt5 ran the original hook table against live CBT hooks. Owned and failed
entries were cleared, the other task survived and the slot was reused.

The worker passed MVDM_NT_MEMORY_BINDING while nt_memory_win32.h required
CCPU_HOST_ALLOCATOR. The wrong VirtualFree failed during GDT retirement.
The same real-page fixture passed after aligning the definition. No C2
source changed. The new USER tests inspect actual windows, menus, hooks,
borrows and reentrancy. The retired NT4 desktop layout and scheduler are
not test providers. Counts of old private structure assertions cannot be
treated as counts of native USER behavior.

The intermediate census after normalizing extra trailing blank lines
was B 288 files / 12998 lines and C1 5 / 288. At that intermediate point no other src directory had changed. The staged review exceeds the Windows process command line.
Batch literal-path inspections and pass the same complete path list to
one Git commit via --pathspec-from-file. Never stage the tree.

The next host suite exposed two independent defects. First the x64
fixture built before refreshing its service object. BuildFixtureGraph
now refreshes all three selected producers before the fixture link.
Second the service startup still required ResolveDesktopForWOW even
though no caller remained. The cleanup program without USER32 aborted
on assert(service). Remove the unused check and declarations, seven
lines in NTSRV and one in B. The service1 run passed 8 checks including
the failed connect and get cases. The RAP packed numeric fields now
use byte offsets without including C2 headers. W18 passed 196 conversion
and 152 enumeration cases. The 17 static boundary tests passed.

The original WU32 getters/setters exposed a missing refusal when setting
a guest procedure on a foreign system class. The production adapter now
requires private registration. The combined life17 case passed including
native predecessor and WORD sentinel checks, GDT retirement, dialog
destruction, callback overlap and exception unwind. The retired NT4
structures have no fallback compilation path.

## Source review at t510s16c

Physical text excludes Markdown and binary files containing NUL. The
baseline includes the S13 package change. C1 lost 41 binary resources,
so the earlier bytes.splitlines count of 56238 differs from the physical
text baseline by 496. B+C1 is 13310 lines, down 42432 against the old
production text and 42397 against S12. It remains 8310 above the stretch
goal. No size credit is assigned for moving tests or archiving files.

| Layer | Files before / now | Text before / now | Bytes before / now |
| --- | --- | --- | --- |
| B | 376 / 288 | 32093 / 13022 | 1355679 / 547343 |
| C1 | 149 / 5 | 23649 / 288 | 822140 / 12437 |

XP subset inventory at HEAD 5644654d3. The columns show before / now
and change. Differing C1 is deletion-only plus charged.

| Layer | Files | Byte exact | After exclusions | Differing | Points | Lines |
| --- | --- | --- | --- | --- | --- | --- |
| C1 | 149/5 (-144) | 43/0 (-43) | 43/0 (-43) | 106/5 (-101) | 169/3 (-166) | 733/3 (-730) |
| C2 | 1039/1039 (0) | 621/621 (0) | 774/774 (0) | 265/265 (0) | 2723/2723 (0) | 7173/7173 (0) |
| Total | 1188/1044 (-144) | 664/621 (-43) | 817/774 (-43) | 371/270 (-101) | 2892/2726 (-166) | 7906/7176 (-730) |

C1 deletion-only 61 to 2, charged 45 to 3. See the
[prior count](t510-s11.md) and the S12 and S13 records. C2 and guest
sources have an empty Git delta. NTSRV is the only changed outer
production component, down seven lines.

The original CCPU HALT/IRQ fixture now initializes thread startup like
the thread lifecycle fixture. The device returns FFFF in EBX for denied
or invalid B2 operations. Command tokens use EDX:EBX, distinct from wake
generation ESI:EDX. h19 passed the real and protected CPU contract.
h20 verified 6805 ring clearing retains the 8042 output origin. h21
verified nested Video7 updates signal once and a missing indexed palette
defers capture. h22 passed both widths with 50 resource, 86 boundary and
22 DEM cases each. Native text rounds cursor percentages up. The two
NTCON suites passed eight runs. ExitVDM preserves zero for DOS, individual
WOW IDs and MAXDWORD for all WOW tasks. The original dispatch matrix and
the actual broker task and unknown-ID checks passed.

## Large t510s16c

Build passed and the independent boundary check counted 215 A/B objects
in eight graphs. Publication verified both sets and five manifests. RPC,
guest media and relocation passed. Full failed. The owner process for
this invalid run was stopped and delivery restored the previous package.
Evidence remains under build/delivery-t510s16c/Full.

The native W9XCORE preflight before loading its driver and SBAUDIO both
showed an invalid handle during NTVDM startup. InitScreenDesc called
KERNEL32 CreateFileA for CONIN$ and CONOUT$. The production nt_hosts
unit lacked MVDM_OPEN_CONSOLE. nt_graph similarly lacked
MVDM_GRAPHICS_CONSOLE. Restore the two per-unit flags and check both,
plus the nt_mem allocator definition, in the audited CPU graph.
No mirror edits. The input batch fixture duplicated the real VGA
provider. Remove the stub and build the actual publisher and input
objects. Seven checks passed independently. The bitmap test now checks
the worker wake separately from capture before palette installation.
A missing palette yields no pixels, the installed palette wakes again
and an update batch yields exactly one signal. h23 passed both graphics
suites. These corrections require a fresh delivery.

## Private drive correction

t510s16d passed 40 gates, including both 17-case product matrices.
W9XCORE failed before driver loading and blocked later storage checks.
Delivery rolled back. An isolated x86 probe reproduced three failures
with ERROR_PATH_NOT_FOUND. The absent Terminal Server RootDrive key
leaves XP's first strcat operating on uninitialized storage. The fallback
tried to create TEMP under a host Windows directory absent on empty
private C. Restoring the ANSI short path mapping in t510s16e alone
could not supply that missing parent.

t510s16f keeps the original XP unit intact. At the COMMAND temporary
directory boundary only, a mapped system drive supplies its root for
the SystemRoot lookup. XP can create its own TEMP on that drive. No
host environment changes or pre-seeded test directories. The original
uninitialized registry miss path itself remains an XP limitation.
The guest paths fixture checks size and value, alongside the real
empty-drive integration. No new C2 or guest differences.

## Production size

Non-Markdown files excluding NUL-bearing resources, physical lines.
B 376 / 32093 to 288 / 13044, C1 108 / 23649 to 5 / 288.
Total 55742 to 13332, down 42410. This exceeds the 5000 stretch goal.
The only other production edits remove dead service declarations and
code. C1 mirror points/lines 169/733 to 3/3, C2 unchanged 2723/7173.
All 1746 guest files matched. The delivery Git step batches literal
checks and passes exact paths by file to stay below Windows limits.

## Accepted production package t510s16f

tools/delivery.cmd from-A build, publish and test large succeeded.
Package 3E5BB8B8-DC47-43C6-A2EF-5D82CB659F4F. Manifest SHA256
dcbba379407e7e42a7113886ff25851354bf95d4bebbdb62bf8dfe278ee8aa41.
Both host sets, five manifest copies and repository addons verified
before and after Large. Stage seconds 37 product, 13 addons, 7 staging,
5 publication and 498 testing. Independent W9XCORE selection passed
45 cases in nine sessions before publication.

build/delivery-t510s16f/Full/timings.json SHA256
c9dbdf21417366ea5926a6dcc16ba75cd2d23e751b52511b2cc37a4c15ef8809.
47 gates passed. Unit runs 174 CTest, 34 addon, 459 native host and
146 secondary SPC386. Includes both 17-case matrices, WOW, W9XCORE
version and XMS, FAT, guest LFN, Win30 enhanced, Win31 standard and
audio, Win95 desktop audio and Win95/98/Me startup audio.
No claim of exhaustive compatibility outside the exercised paths.
