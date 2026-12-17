# T500 reopened review

[Scope](../../history/m0-t500-s12-closure.md).
The [opening inventory](t500-inventory.json) lists worker lookups.
At ce9307b16, 31 lookups include 16 uses of 14 added exports. Of 19
private B1 operations, six is INSIGNIA only. Two and nine are reached by
the temporary 7F80 diagnostic API. Prior usage is not an exemption.

## S7

Reconcile the guest List of Lists with DOSWOWDATA and the actual CDS
layout before removing the host provider. The opening B1/6 path uses
X00106, X00107 and X00109 in demgset.c. Preserve unrelated mappings.

Candidate decision for S12. INSIGNIA queries AH=52h during real-mode
initialization and returns the V86 address through DDB reference data.
XP kernel31/ldboot.asm uses SYSINITVAR+6Ah. msconst.asm asserts the
offset, lmstub.asm supplies NetCDS and msinit.asm fixes the segment.
Use DOSWOWDATA+8 and packed CDS (67+2+2). The instruction test follows a
nonzero segment and offset through both initializers and checks both items.
Do not use nested Exec_Int at Device_Init. That discarded candidate passed
Win31 editors but timed out twice on Win95 and the old control exited FF
without saving either file.

Remove signed B1/6, all registration storage and its isolated host test.
demgset.c X00106 loses two headers. X00107 and X00109 restore XP.
Four groups +25/-1 become two +4/-1. Cached build, VM executor 3036
and command capture 201 assertions passed. The new test rejects B1/6
through the actual BOP slot. INSIGNIA 8544DEA9 passed the machine test
and Win31 LocalDirectoryControl with directory yield, two VMs, 320
callbacks, diagnostic 54:08 and 54:0A, exit zero. No release claim yet.

Preserve the failed O-drive test. The original c3e49d507 diagnostic worker
and BB964D70 driver, nested candidate and real-mode probe all returned
13 with trace 1022 role B mask 100h. Both guest resolutions gave 1E63h
(00A7:13F3). With CDSCount 7, drive O (14) follows macro.asm GetCDSFromDrv
through SVC_CMDGETCURDIR on each access. cmdmisc.c reads shared =O:
and overwrites the instanced buffer with VA after VB. T481 directory498
covered another NTDOS identity. No fixture relaxation or new host path.
Keep redirected-drive isolation open separately from the B1 retirement.

## S8

Move artificial notification and wake publications into diagnostic builds. Audit the remaining MLTITASK operations.

S7 follow-up. The non-instrumented real-mode driver and the BB964D70
control produced the same Win95 editor failure (exit FF, BOOT and READY,
empty files). Keep this supplemental case open for S12.

Product MLTITASK 57C2DB72 has sixteen signed operations, compared to
eighteen in E73C6D39 built only with mltitask-diagnostic. INSIGNIA has
zero. Product B1 rejects 2 and 9, and guest API selectors 6 and 8 fail.
Only the test worker can inject publication without a real completion.
Production mvdm_vm_continuation still publishes through the wake queue.
Retain 0/1/3/4/5 for PIC ownership, serial acknowledgement and teardown,
7/8/10 for generation registration, retirement and dequeue, 11/12/15
for admission, completion and V86 callback ownership, 13/14 for applying
and confirming output, 17/18/19 for keyboard, unread input and mouse
handoff. These are the existing MLTITASK exception only.
First diagnostic build exposed a misplaced CMake target. Corrected loop
scope. Product instruction test, 3037 executor assertions, 201 capture
assertions and separate diagnostic link passed. No XP mirror growth.

## S9

Remove the short-name worker export and audit ownership of all six LFN wrappers.

S8 diagnostic pair passed Win31 local directory yield with 320 callbacks,
two concurrent VMs, 54:08 and 54:0A, normal exit.

S9 removes worker ordinal 321. Link the existing XP demLFNGenerateShortFileName
and three string helper projections into the DLL. Only 22h (Unicode to
Unicode) is called. A block-local descriptor replaces mutable TEB scratch.
Initial build caught missing RTL declarations, then the unit copy linked
the old shared scratch and collided with helper symbols. Isolate original
oracle and static helpers. Independent comparison (both formats, Unicode,
invalid path and mode), request unit and actual DLL dispatch passed.

Owner refused special permission for each item below. Leave these as
temporary dependencies for joint disposition. No exception granted.

| Ordinal | Outstanding dependency |
| --- | --- |
| 317 | DOS drive and live CDS. Public WOW setter requires prior WOW initialization, OEM getter can lose Unicode. |
| 318 | Mapped full, short and long path with optional SUBST expansion. OEM full name covers only one form. |
| 319 | Label-only slot has no cursor. XP close frees then fails FindClose, XP lookup conflates absent and invalid cursor. |
| 320 | PSP-scoped slot retains search filters across calls. XP public cursor lookup omits them. |
| 322 | Session SUBST. Native DefineDosDevice would change a different namespace. WOW dispatch requires guest selectors. |
| 313 | Mapped Unicode open for W9XFAT and W9XLFN. CreateFileOem cannot represent all paths. |
| 314 | Mapped wide searches for both DLLs. DOS find records lose the native pair of names. |

## S10

Link the original XP time providers locally without worker exports.

Removed 139, 142 and 146. Compile the XP DEM routines for enumeration,
time control and removable CD device detection directly in W9XLFN.
No XP body edited. The immutable DOS epoch is DemInit's UTC 1980-01-01.
The shared ntioapi declaration covers the native volume query.
Both the request suite and separate loaded DLL passed. UTC case
1995-12-08 09:50:01.230 produced 1F88/4E41/122 with XP rounding.
Also checked invalid date, invalid handle, lower clamp and native
creation, access and write timestamps. No real optical media claimed.

## S11

Use the original XP drive table and handle operations for mapped storage.

Withdraw 315 and 316. W9XFAT reads the original XP cdecl UCHAR
demGetPhysicalDriveType (297) over C through Z. demGetDrives builds
the full PhysicalDriveTypes table from the existing guest ProcessDeviceMap
view, even after the first missing drive. Omit CD/unknown drives. Retire
the unused merged logical mask. No dynamic drive rescan added.
Withdraw 323. Open the mapped reparse point with DELETE and delete-on-close
without directory semantics. Reuse one path for ordinary and wildcard
deletion. Contract tests passed for holes, fixed and removable media,
boot state reset, sharing conflicts, read-only files, directories,
partial wildcard failure, handle counts, Unicode and actual DLL loading.
Retain 313/314 temporarily under the S9 disposition only.

## S12

Integrate the paired host and addon candidates and verify the seven outstanding entries separately.

### Final boundary review

Compared the 111 path opening inventory with the tree including dem-local.c
and dem-local.h. The 113 paths comprise 60 Win9x, 7 shared Win3x/95,
3 Win3x, 1 early Windows, 2 mouse, 35 EXE, 2 COM, 2 common and the index.
Only INSIGNIA, MLTITASK, W9XFAT and W9XLFN change product behavior.
The unchanged callers and guest payload findings in the opening audit
stand except where superseded here.

Re-read the worker PE name and ordinal tables. 323 names become 316.
No remaining ordinal moved. Retired numbers are vacant. Counted each DLL
lookup once per caller, verified embedded names and compared XP ntvdm.src
at a2f6d7c93. W9XTIMER uses three XP lookups. W9XFAT uses five XP lookups
plus 313/314. W9XLFN uses eight XP lookups plus all seven entries above.
31 lookups become 25. Of those, 9 uses of 7 private exports remain.
Guest filesystem functions still used by XP source bindings stay internal
when the corresponding external name is withdrawn. The MLTITASK binary
has 18 signed immediate calls for 16 distinct operations. INSIGNIA has none.

The seven entries are deferred by owner direction. No grant. Resolve
mapped opens, enumeration, paths and SUBST against one session namespace
before attempting to move them. Check Unicode round trips and nested
drive mappings. Treat search slots together with label-only results,
PSP termination and cross-entry continuation. Avoid a competing handle
table. An OEM-only implementation would lose existing guest behavior.

Release includes all 26 addon outputs. Verified each manifest hash.
W9XTIMER and ten utilities differ in six bytes each from c3e49d507.
The PE header and debug timestamps changed during relinking. No code
changes in those images. The launcher staging test passed 10 cases.
A private installation must stage both DLLs and both shared VxDs
before launch. Older copies require removed worker services.

### Delivery

[Receipts](t500-s12-results.json). Cached build and matching 13-file
host package C7438169-4EE3-43D2-8D6B-D5AF65E4D180 verified in assets/release
and O:/WINNT/system32. Both CPU profiles passed, 1077 unit cases.
Full passed 38/38 in 1039930 ms with no retries. Async read and write
passed. Win95, 98 and Me private copies each checked ten addon images,
Unicode directory contents, exact data, deletion and unchanged source
inputs. The final Win31 and Win95 paired editor runs verified two
saved files each via guest USER input. Prior intermittent Win95 empty
files remain unexplained. These checks do not cover the failing S7
redirected-directory scenario.

After verification, owner separately authorized only the existing
PATCH pairs in W30 and W31 and those pairs plus W9XLFN.DLL and
W9XFAT.DLL in W95C, W98C and WMEC. Verified 16 replacements against
release and 150 unchanged control files against their pre-install hashes.
No installed-system boot or configuration rewrite.
