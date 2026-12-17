# T500 S13 MLTITASK delivery

Follow [S12](../history/m0-t500-s12-closure.md) on owner request.
[Current](../states/CURRENT.md) controls admission. Review the retail
and diagnostic B1 operations, XP COMMAND entry, VM lifetime, display,
input and indirect dependencies. Prefer XP restoration, then elimination
of redundant work. Require a reason for each remaining responsibility.
Compare EAX identifiers and propose contiguous ECX numbers starting at
zero. Keep the guest 7F80 API distinct. P1–P2 were read-only. The owner then authorized the 14-operation plan,
EAX 0x31717A5C, Large delivery and the five paired driver updates.

## S13 P3 implementation

Owner selected B1 EAX 0x31717A5C and the proposed ECX column from
the [operation audit](../etc/evidence/t500-s13.md). The historical P2
alternatives were not shipped. The 7F80 guest identity remains unchanged.
Tests and monitor code use the new numbers. Test-only 248/249 never
appear in retail. An unrecognized B1 falls through to XP virtual_device_trap.
Old magic is rejected by the private runtime dispatcher test. Both drivers
check for EAX zero after open. No mixed-version guest boot claimed.

The retail binary has 16 immediate calls, covering 14 distinct operations.
Operations 3 and 9 each have two callers. Registration and arming occur
under ICA after VPICD ownership. The guest reloads the entry serial for
each dequeue. The host acknowledges that exact serial on empty under ICA.
Only a successful ACK returns ERROR_NO_MORE_ITEMS. The guest retains
the physical EOI and existing error handling. No new pending state.

The worker reads the command descriptor and VMM frame once, selecting
08h or 0Ah at CS and the wrapped previous IP. The diagnostic observer
reads its own evidence independently. Text plus optional video is packed
once into a ticket-owned allocation before locking. Guest application and
cancellation remain separate from copying. Keyboard and mouse share
descriptor acquisition and job lookup. Single key insertion uses the
existing multi-key call. The production diff excluding Markdown is
19 files, +139/-161. No measured speedup claimed.

## Mirror accounting

Baseline 59873e722. XP SP1 a2f6d7c93, same mappings and exclusions.
The only edited mirror is src/mvdm-host/softpc.new/host/src/nt_bop.c.
X05126 now includes the existing command header. X05134 restores the
original blank line. X05136 retains the registered dispatch after the
service byte is consumed. Both line resets still identify the same XP
statements. The 12 surviving groups in this file match the recomputed
inventory. The command branch remains necessary for per-VM native work.

| Non-guest measure | Before | After | Delta |
| --- | ---: | ---: | ---: |
| Files | 1384 | 1384 | 0 |
| Byte identical | 858 | 858 | 0 |
| Identical after exclusions | 1056 | 1056 | 0 |
| Different after exclusions | 328 | 328 | 0 |
| Groups | 3098 | 3097 | -1 |
| Changed lines | 33149 | 33148 | -1 |
| nt_bop.c groups | 13 | 12 | -1 |
| nt_bop.c added / removed | 21 / 11 | 21 / 10 | 0 / -1 |

The XP effective delta also removes one group and one changed line.
No template, omission, exclusion, compensation or accounting changes.
Raw nt_bop.c Git edit +2/-1. All 1746 original guest files remain
byte-identical. No new private DLL APIs or changes to the seven
[temporary dependencies](../etc/evidence/t500-reopened.md).

## Verification

[Receipts](../etc/evidence/t500-s13-results.json). Cached Ninja build,
13 host files verified in assets/release and O:/WINNT/system32.
Only ntvdm.exe changed input identity. Only MLTITASK changed in the
26-image addon set. The addon manifest preserves candidate status.
Seven focused x86 tests passed. The diagnostic Win31 local-directory
control used two DOS VMs, 320 callback checks, 54:08 and 54:0A and
normal exit. It does not resolve the S7 redirected-drive issue.
Full passed 38/38 with 1077 cases across the unit checkpoint and both
CPU profiles in 863066 ms total. No gate retry.

The paired retail Win31 and Win95 runs verified two saved files per
installation using guest USER and mouse menus. Private Win95, 98 and Me
copies each verified ten staged images, boot, Unicode file data, deletion
and unchanged source inputs. These are separate checks from editor
acceptance. No Win98 or Me editor claim.

After verification, replaced only PATCH/MLTITASK.386 in O:/W30, O:/W31
and the WINDOWS roots of O:/W95C, O:/W98C and O:/WMEC. Five transactional
updates matched the release hash. All 161 selected control hashes stayed
unchanged. No original installation was booted or reconfigured.

S13 closes with the owner-selected contract. No new exemption, queue
change or follow-on implementation is implied.
