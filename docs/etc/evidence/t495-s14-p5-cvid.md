# T495 S14 P5 C-VID initialization and CHAIN4 writes

Owner selected one Large delivery after all three changes. The base is
1275a12fc. The read-only peer snapshot is SoftPC 21ce93d7 (also checked
against b0fabf53). The worker remains x86. No guest, Compat, ABI, build
generator, runtime switch or second renderer changed.

## Local frames

All 31 sevid files and sinit011 through sinit013 keep their per-invocation
IUH arrays and capacities. The trailing declaration comments are removed.
A normal rule saves the old pointers and binds its own array. Continuation
labels use the live caller frame without rebinding. Restoration is unchanged.
The peer still carries its own declaration comment. Equalizing the comments
requires a peer change too.

The [entry list](t495-s14-p5-zero.csv) records every peer memset by rule ID.
All 232 corresponding pinned XP entries allocated LocalIUH with malloc.
The audit compared both trees with entry clearing omitted. It tracked defined
bytes of each local slot, using the x86 low byte/word, high byte UOFF_15_8
and whole-word casts. It followed generated conditional branches, local gotos
and tail transfers to L labels, intersecting initialized bytes at joins and
iterating loop edges. Calls of other S rules preserve the caller's frame.
The missing-byte mask uses bit 4*i+b for byte b of slot i.

Seven sevid000.c DWORD entries consume a 32-bit slot after a 16-bit write.
S_2089, S_2097 and S_2101 leave bytes 10 and 11 initially undefined.
S_2093, S_2105 and S_2117 leave bytes 6 and 7 undefined. S_2109 leaves
bytes 14 and 15 undefined. Seven such reads occur locally and eleven in
the peer without the clears. Later shifts or writes can mask the unused
bits, so no visible failure is inferred from this alone. Use the same
bounded entry clear as the peer for just these seven. No blanket frame
clear was added. The other 204 sevid and 21 sinit entries keep XP's
non-clearing behavior. No missing definition was identified there under
the generated control-flow assumptions. This is a static classification,
not exhaustive execution of every continuation or a claim about arbitrary
external entry into internal labels.

The storage tests check 1062 lifetimes, capacities, exact declaration and
rule-specific initialization. Negative mutations include missing, narrowed
and unrequested clears. No other storage change is included.

## CHAIN4 write mode 2

The original stores always took REGBYTE of the expanded color. Select
the byte at (destination & 3) after logical operations and masking.
Keep the XP left side and use the peer right side. The target address
selects the plane separately for each byte, including the second byte
of an unaligned word. The four byte rules S_2877..2880 and four word
rules S_2893..2896 are reached through setWritePointers and chain4_evid
slots 13..16. Their twelve stores correspond to X12024..X12035.

The existing vector-binding unit now checks four address residues, 16
data nibbles, four logical operations, two plane enables, two bit masks
and byte, word and DWORD writes. Byte and word use the real write glue.
DWORD uses SAS. The oracle computes expected pixels from the nibble and
distinct latch bytes, checking adjacent untouched bytes too. Coverage bits
3*s through 3*s+2 denote the byte and two word stores for table slot 13+s,
as observed at enabled destinations. This is a behavioral coverage mask,
not compiler instrumentation.

On the old source the same test failed in all twelve positions (fff).
The four dispatch groups produced 336, 504, 1232 and 1848 mismatching
bytes, 3920 total. One example wrote 1f instead of 30 at 101 for a word
starting at 100 with input nibbles 0 and 1. The corrected source passed
3072 cases with zero mismatching bytes and a zero failed-site mask.
Existing DWORD read, legacy plane and CHAIN4 mode 1 checks also passed.

## Mirror accounting

The [receipt](t495-s14-p5-result.json) identifies the inputs and per-file
measurements. SequenceMatcher with autojunk disabled counts physical XP
lines including terminators. No excluded branch changed. P2 census33 and
P3/P4 updates were rechecked against all 3164 pinned XP blob IDs. Unchanged
files reuse those measurements by SHA256. No paths were added or removed.
The 1746 guest files remain identical. Two README paths are metadata.

| Non-guest mirrors | Before | After | Delta |
| --- | ---: | ---: | ---: |
| Files | 1418 | 1418 | 0 |
| Byte-identical | 857 | 857 | 0 |
| Identical after exclusions | 1054 | 1054 | 0 |
| Different after exclusions | 364 | 364 | 0 |
| Remaining points | 5388 | 5400 | +12 |
| Remaining lines | 37380 | 37404 | +24 |
| Raw intervals | 11623 | 11635 | +12 |
| Raw changed lines | 160710 | 160734 | +24 |

34 mirror files change +53/-53. sevid000.c changes +8/-8, sevid024.c
+5/-5, sevid025.c +9/-9, each other file +1/-1. The same 34 files
against XP move from 2217/3364 to 2229/3388. Against the same peer
with only CRLF normalized they move from 488/1989 to 481/1975 by
SequenceMatcher. The seven entry expressions now agree. The twelve
store right sides match while historical left-side spacing still differs.

## Large delivery

The cached x64/x86 build passed. A transient process name stopped the
first preflight before any publication. After the shared directory was
idle, E641E06E was published to assets/release and O:/WINNT/system32.
All 26 image hashes and both manifest pairs matched before and after
acceptance. 875 unit cases passed, including the vector fixture in both
CPU profiles. The 198 cases outside the unit selection are not counted.
The Full runner reused the complete unit checkpoint. The first run passed 34 gates.
wow-native-launch stopped before guest launch when its package ownership
check saw broker PID 7148 in O:/tmp/n1FA, the concurrent DOS4GW test
package. The DOS4GW trace identified its own child and that gate passed.
The private desktop check was ready. Once the first run and cleanup
finished, the same frozen inputs passed wow-native-launch and the pending
wow-sol-options gate. All 36 gates have passing evidence. The retry
does not establish that the runner contention itself was repaired.
