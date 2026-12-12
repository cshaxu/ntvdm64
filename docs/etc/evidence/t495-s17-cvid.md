# T495 S17 C-VID point controls

## P1 — XP first

NTVDM64 855ce9848, XP a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
SoftPC 01e07bd8. Read-only peer S8 coordinates identify the intervals.
Every replacement comes from the local original template. All 34 rendered
originals matched the pinned XP Git blobs. No renderer or ABI change.

| S8 ID | Rule | Restored XP expression or continuation |
| --- | --- | --- |
| 57 | 2654 | IU8 save |
| 58 | 2654 | IU8 reload |
| 60 | 2656 | IU8 save |
| 61 | 2656 | IU8 reload |
| 63 | 2657 | low WORD |
| 64 | 2657 | offset 16, width 16 |
| 108 | 2706 | L21_167if_d |
| 110 | 2708 | L21_177if_d |
| 112 | 2712 | L21_185if_d |
| 114 | 2714 | L21_195if_d |
| 116 | 2718 | L21_203if_d |
| 118 | 2720 | L21_213if_d |
| 120 | 2724 | L21_221if_d |
| 122 | 2726 | L21_231if_d |
| 125 | 2729 | L21_241if_d |
| 129 | 2729 | L21_239if_d |
| 131 | 2729 | L21_245if_d |
| 134 | 2729 | L21_247if_d |

2654 calls 2655 which calls 2649 twice. 2656 calls 2657 which uses
2643, 2649 and 2655. 2649 reduces to 2643. The worker byte rule takes
its value from latch 1280, gated by enable 1320 and address parity.
The data operand owns neither address, mark nor count. The final IU8
loads pair with IU8 stores and zero extend before the full r3 assignment.
Restoring the store alone leaves an indeterminate upper part in the old
wide reload. Those isolated trials are diagnostics only. The final
2657 reads initialized halves of the full incoming register.

For modes 0–3 add 6 times the mode to each of these rule numbers.
2705 calls 2706, 2707 calls 2708, 2709 calls 2710 then 2708.
Copy enters 2729 directly or through 2730 and 2731. In 2730 the
first return transfers to L21_251if_d across the other arm. All 19
call edges reach return or leave without consuming LocalIUH again.
SAVED holds a borrowed pointer while the outer automatic array is alive.
Continuation entry bypasses enter. Its zero CopyLocalIUH cannot restore
the old pointer, but the caller has no remaining local read. No FP
storage is allocated by these moves. Ordinary nested entries still
save and restore the pointer. The static test rejects a synthetic live
read. Forward L21_19if_d and other live-frame transfers remain unchanged.
No performance exception was claimed.

### Controls

Use the x86 worker Ninja compile and link arguments for the vector
fixture. Put the affected rule objects before the original archive.
Render isolated copies of 017/019/020. In a second set fill LocalStorage
with 0xa5 on ordinary enter in the experimental input only. Validate a
single Git U0 change per trial relative to the corresponding baseline.
Repeat with pairs 57/58, 60/61 and 63/64 and the combined restoration.
The x64 host family does not execute a separate x64 C-VID engine.

Each of 46 runs compared 128 samples. Each sample writes four IU32s
(latch, low, high, total), 65536 dirty bytes and all 262144 plane bytes,
then exercises an ordinary Copy byte write. Use modes 0–3 backward RAM
byte/word/dword plus Copy byte from RAM and video, and Mode 1 DWORD
write/fill. Both source and destination parities, destination 0x108/109,
count 5/6, latch 0xd4c3b2a1. Input bytes i*13+5, plane bytes i*37+(i>>3).
Each 41945088-byte stream matched SHA256
592389a50258e865cb45b837520e89622f36c2ed34170cfc86100448261466fa.
Empty pilot files were discarded. A further 12 runs on 2729 (baseline,
four isolated calls, combined under both initializations) covered 48
samples each including RAM/video Copy WORD and DWORD callers. SHA256
04ed41cef3b1e2f25636a8023f3f2f3c79ac080fa7f3824ef74e2f34b288f5c5.
Independent tests check latch-derived data, neighbors and bitmap bounds.

The odd-destination video input missed the last byte from 0x700 and
0x701 at both counts before and after restoration. This is independent
of continuation lifetime. The owner subsequently authorized P2.

XP U0 315 (+503/-1167) to 297 (+484/-1136). Combined non-excluded
inventory 3485/35631 to 3467/35581. Peer S8 18 (+31/-19) to zero.
Original 37, renderer and adapted 38 match S8 byte for byte.
S9 2a47eb53 and 6e7de3da subsequently changed the two copy counts.

Cached build without the unrelated /GL trial, package B23F4DC6-725C-421B-8AA4-71F5A8A08579
to assets/release only, 13 hashes and both manifests checked. Six
template checks and 878 unit runs passed. P1 is a Small checkpoint.
Extra integration used the wrong WOW observer (exit 64). Only a fresh
Full on P2 can close S17.

## P2 - CHAIN2 video byte copies

The owner added the two SoftPC S9 corrections. In 019 S_2698 (XP
1550-51, forward) and 020 S_2729 (XP 1225-26, backward) the odd
destination branch calculated an address without consuming a byte.
It subtracted one anyway. The bit extraction overwrites r21 before
any other use. Remove its one assignment and the premature decrement
in each branch. Keep the actual loop, RAM source path, offsets, frame
lifetime and mark code. No generated edits or renderer changes.

Use c_ev_write_ptr.b_fwd_move and b_bwd_move with a video source
0x700/701 and guest destination 0x108/109. Physical address for a
logical cell n is 8 * floor(n/2) + n % 2. Compare the entire 256 KiB
image including 0x5a neighbors after moving bytes 0x30+i. The same 64
nonempty cases (lengths 1-8) produced these mismatch counts.

| Local build | Forward | Backward |
| --- | ---: | ---: |
| P1 | 16 | 16 |
| Only 019 fixed | 0 | 16 |
| Only 020 fixed | 16 | 0 |
| Both fixed | 0 | 0 |

The final 72 include zero length, also clean. The permanent test runs
on both CPU profiles. Both changes match SoftPC 6e7de3da. Raw Git U0
and numstat against that tree are empty for original, renderer and new. A final
byte comparison at a5723927 also matched all 76 files.
Against the final peer, P1 needed two deletions (four lines).
XP template count ends at 299 (+484/-1140), 3469/35585 combined.
S17 net reduction is 16 points and 46 lines. From 855ce9848 the
production patch is +31/-23 and tests +59/-4. Physical mirrors unchanged.

The extra P1 Full also rejected a preexisting audio destination and
a concurrent broker. P2 uses worker-window-snapshot and lets the
fixture allocate the Win95 destination. Only P2 runs count below.
See [the delivery receipt](t495-s17-result.json).
