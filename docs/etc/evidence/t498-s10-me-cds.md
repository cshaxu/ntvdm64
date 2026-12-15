# T498 S10 P2 — Me IOS investigation

## Reproduction

Base c4ecbcd086. Retain the ten-file release. Repeat the
[exit probe](t498-s10-core-exit.md) on a fresh installed Me copy per run.
The control host used the 13 frozen files of 941D68F4-B17E-4B60-9F0B-92CA5DE22E29,
with a fresh identity per stage. Worker input SHA-256
C16C904A55CEA2A7D6E42110C8280F558CCE2AE933182441EEC8F020E0E5DEE1
matches the worker paired with the diagnostic map.

| Trial | Result |
| --- | --- |
| Separate core, all drivers | Same 0E frame at 86 s as S10 P1 |
| Same, timer disabled in copied launch profile | Same 0E frame |
| Same, LFN disabled instead | Earlier Windows protection error. Inconclusive |
| Repeat with paged observation | Same 0E frame at 97 s |
| Two debugger trials | Neither reached the guest condition. One stopped in NTVDMD.DLL and one terminated. Exclude both from guest conclusions |

All six stages were retired and all four protected input digests per
stage matched. Retained drive copies removed. VSB messages adjacent to
a host debugger stop are insufficient to attribute the fault to audio.

## Address attribution

Two matching frame observations with no unreadable guest RAM pages
showed the same exception record (0E, selector 0028, C003C2C2).
For these images the guest IOS device descriptor at C003AAB8 identifies
device 0010. Its service table at C003AA54 leads via slot 0A to the IOS
dispatcher. Function 2 at C003C29B subtracts 64h from the request's
dword at +6 and uses the result as ECX in a store to EBX+ECX at
C003C2C2. Several callers derive the request size by adding 58h to
the offset and storing only its low word. The exception screen runs
after the fault and its live registers cannot establish the operands.

## First fault

In a private diagnostic Ninja tree, compiled a test-only copy of
c_xcptn.c with conditional logging on the guest page fault above.
Used the local x64 and x86 build and a disposable runtime with only
the worker replaced and restamped (input CFFC1C1608750C487BB2BAA45A4B1E3F7A1F4F10059803F364CAB0E33B77331D).
No mirror or installed binary edits. The second staging attempt stopped
on the existing output directory. One instance ran. Frame matched at
92 s and the exit probe stopped at stage 2.

- Guest PF 2, CR2 4B79BE88, EBX C279A888, ECX 89001600, ESI 16BC,
  EDI C6320BF8, EBP 3. Request size 16BC, offset 89001664. Stack
  returns C003C23A, C02C238A, C02AC74A, C02AC67C, C02AC7AE, C02B058A.
- Drive 11h (R) resolved through a redirected-drive entry flagged 81h,
  byte C0h at +0Fh. Decrement gave BFh. IOS lookup failed, leaving
  EBX=3. Reading [3+4] produced 89001600 from the interrupt vector
  table. This explains both the truncated allocation and the write
  address exactly. No audio assumption is needed.
- All three guest snapshots show R as the only populated IFSMGR
  entry. NTDOS [CDS](../../../src/mvdm-host/inc/curdir.h) uses 67+2+2
  bytes. Actual entries at 9140, 9187, 91CE through 982F. Me tables
  at C00389B4 and C032DBBB instead hold 9140, 9198, 91F0 through
  99D8. The DOS list at A96 stores 0914:0000 at +16h.
  9140h + 17*88 + 43h = 975Bh = 9140h + 22*71 + 1. The word there
  is 5C3Ah, the colon and backslash of the W root.

## Startup readers

Used a second build-only diagnostic copy of ccpusas4.c observing
guest physical reads of AAC, AAE and 975B. The first log saturated
before IFSMGR. Repeated with protection-mode filtering and wider
context. The auxiliary store trace also saturated before the target.
Three runs gave no completed exit receipt (absent, stage 2, stage 2).
No product or original Windows executable changed.

In the Me copy the NUL device chain reaches IFS$HLP$ at 40B0. IFSMGR
reads its data at 40D4 and the far pointer at +0C there. At C037ACD2
it obtains the DOS list at 00A7:0026, takes the count at +21h,
DPB at +0 and CDS at +16h. At C037AD28 the loop uses stride 58h.
At C037AE25 the code tests mask 1000h at CDS+43h. For R the selected
pointer was 9718. The first byte was zero, so subtracting ASCII A
produces BFh. A separate AH=52 reader at C037F40E also computes a
table with stride 58h. DOSMGR at C03881D5 retains the original
CDS pointer separately and the C023A12F copy crosses 975B in both
secondary VMs. Do not assume one IFSMGR change fixes those consumers.

## Repair and experiment boundaries

Reuse the existing 2560-byte RMM global V86 allocation. The DOS7 CDS
at C0h ends at 9B0h. A 64-byte copy of the original DOS list there
fits with 16 bytes spare. Replace only the copy's +16h pointer.
Temporarily lend this list to the matched IFS$HLP$ data slot and
two matched Exec_Int clients. Restore the pointer only if still owned.
Keep the RMM one-shot list distinct.

The withdrawn size experiment used the following path. DOSMGR takes the real address, hardcodes 58h, computes 8F0h and calls
AddInstanceItem. Match that descriptor, the sizing code and all four
adjacent values. Set the descriptor size and the corresponding DOSMGR
data to 47h stride and 736h total before registration. Original
instructions, files, guest media and NTDOS data remain unchanged.
End the registration hook at Sys_VM_Init. If unlink fails its inactive
entry still chains. The same lifecycle applies to the merged prototype.

| Temporary candidate | Me paired result |
| --- | --- |
| IFS list alone, 973B0E99 | Two passes. A third had both END files but wait 258, exits 259/259 and a Stmgr MSVCRT.DLL error. No success credit for that run |
| Correct DOSMGR sizes and array queries, 6ACFA8F4 | Two passes. IFS slot restored to 00A7:0026, both 88-byte tables point to D0C0, no phantom R and the real CDS remains at 9140 |
| Delayed restore alone, 5A9B2371 | Pass, but the late scanner still read the real table |
| Unqualified client lookup, 76A48AE1 | No BOX receipt. Discarded |
| Caller qualification, 8677D59E | Pass. Late scanner still ran after Init_Complete |
| Record late caller, 3011C235 | Pass. Three private queries, late client in EDX, different from EBP |

The first revision serves the scan until Sys_VM_Init. A diagnostic
repeat showed neither C037AD16 nor C037F40E nor C0387471 reading
the native list field. C03881D5 still reads it by design. At C023A12F
each secondary VM's copy after the first 400h bytes now has 336h
remaining instead of 4F0h. This accounts for all 442 excess bytes.

## First revision and test identity

Compiled the local x64 producers with tools/build.cmd x64 and the
x86 release preset with a separate Ninja tree and wow32 target.
All diagnosis sources, maps, traces and private host packages are
disposable. The unmodified host remains the normal acceptance target.
Reassembled the S4 merged prototype with the new RMM owner and the
shared Sys_VM_Init event. File identities before cutover are

| Image | Bytes | LTEXT / LDATA hex | SHA-256 |
| --- | ---: | --- | --- |
| RMMCMP95.386 | 4906 | 4C1 / 5A | 0BF79EE006FC96573A6BCED366D4B8067FD0B3EDF0742CE9F65C9C0B8249B1D5 |
| W9XCORE.386 prototype | 9935 | F4F / 29D | 580CACF64CBBD3070AEB8D5D33A0D05F74097F93417826BCA9E2C889D82410B7 |

The merged code grows 710 bytes over S4, data grows 16.
The V86 allocation stays 2560 bytes. The new registration path
uses PUSHFD, PUSHAD and a local call (40 bytes total before chaining).
No per-operation heap and no new file. Private builds consume the
same DOS7 CDS as the existing RMM owner.

Fixed a fixture enum name collision and an invalid positive control
that put the return address exactly on a page boundary. The site guard
rejects such a caller correctly. Rebuilt the instruction fixtures.
RMM and core passed directly. node test/addon/verify-units.mjs
with a fresh output root passed all 34 groups in 84486 ms.
See [RMM tests](../../../test/addon/win9x-drv/w9xcore/386/rmm-machine-test.c).

## Parallel DOS regression, first revision

The above images used the checked-in S10 probe (16A66CDA) with the
original eight yields. Both forms passed on Win95 with the S2
frame matches, parents 3354/3355. Me passed with the instrumented
separate image and regular merged runtime, parents 3318/3319.
All successes require both RUN, PRG, END files, VM IDs 2 and 3,
PSP 3606, DTA segment 3607 and BOX words 3,0,0,0,0,0.

Win98 failed both forms with only A.RUN, wait 258 and exits 259/259.
Same host original CCC8D6F9 passed, new separate repeat failed.
Delaying the launcher 12 seconds gave only B.RUN on the separate
case and a pass on the merged one. A separate copy adding INT 28h
during peer polling passed on the separate driver. These variations
do not replace unmodified acceptance. Partial builds with only
the registration correction (97C78EB2) repeated the A-only timeout.
Only the private view (13FF98A0, hash verified in the running stage)
passed with the unmodified probe.

The additional idle notification failed on the merged image. Do not
change the tested peer wait. Retire the temporary probe. The length-only
change 92574942 repeated the same timeout with just A.RUN.
Stride alone D31E7BA3 passed. Stride and copy length together
9747BDB5 timed out with only A.RUN even with the original descriptor size.

## Reduced candidate

Retain the IFSMGR view and the two caller forms, including the one using
EDX during Init_Complete. Restore the IFS slot at Sys_VM_Init. Remove
all changes to DOSMGR registration, so its original 88-byte stride and
442-byte excess remain a separate issue. No claim of correcting all
native directory instancing. No added hook, registered instance, or
DOSMGR data edit in this candidate.

| Image | Bytes | LTEXT / LDATA hex | SHA-256 |
| --- | ---: | --- | --- |
| RMMCMP95.386 | 4822 | 3B5 / 52 | A13A74A1BF0E57CFAA496368EED6C06FE7AC6CD946079BDFC721C9C6A79A7F2C |
| W9XCORE.386 prototype | 9855 | E43 / 295 | 31020C77B353BA7660453FCE4896E3162D5965F07EAF842631E11BD9489DD955 |

Merged growth over S4 is 442 code bytes and 8 data bytes. The extra
stack inside the existing saved-register region is at most 8 bytes
during preparation. The query saves 32 bytes for the two supported
client forms. Unrelated requests tail chain, with the startup branch
inactive after Sys_VM_Init.

## Exit acceptance

The reduced candidate passed RMM and merged core instruction tests and
all 34 addon groups in 84701 ms. Unmodified BOXTEST 16A66CDA gave
3,0,0,0,0,0 with both sets of RUN, PRG and END files, VMs 2 and 3,
PSP 3606 and DTA segment 3607. Second parent 3606 in all six cases.

| Guest | Separate first parent | Merged first parent |
| --- | ---: | ---: |
| 95 | 3354 | 3356 |
| 98 | 3359 | 3361 |
| Me | 3318 | 3320 |

Both 95 runs used the two qualified display responses. All stages retired,
original protected inputs rechecked. These tests stop the private host
after the receipt and do not establish a full Windows shutdown.

Published the separate image under the original ten-file contract through
PublishTransaction.cmake. Only RMMCMP95.386 and the addon manifest changed.
Verified all published hashes and ran verify-baseline.mjs. Seven identical
images, three VDDs differing only at both PE timestamp fields. The merged
prototype is outside the release. Diagnostic comparison follows.

## Paired diagnostic check

Used the same isolated host and S4 Win16 queries with the two reduced
images verified by digest. RMMC 1/1, TSRA 1 with one publication and
PDBP 63 with zero faults in each run. PSP counts follow.

| Guest | Separate | Core |
| --- | ---: | ---: |
| 95 | 1983 | 2074 |
| 98 | 4240 | 4236 |
| ME | 7633 | 8086 |

Both Win95 cases used the S2 responses. Removed all six stages and verified protected input hashes.
