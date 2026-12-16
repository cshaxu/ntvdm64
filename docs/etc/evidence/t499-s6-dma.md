# T499 S6 controller DMA

Main 4ea64aacf, XP SP1 a2f6d7c93, read-only SoftPC 540adadc. The
[review plan](../operations/t499-mirror-reviews.md) aimed for three
functional differences. Four survive. The owner explicitly retired
internal reverse WORD transfers after reviewing the direct-test impact.
No VDD source or export changed. No physical floppy or raw disk was used.

## Controller consumers

* nt_rflop.c calls dma_request on channel 2 for read, write and format.
  The guest controls direction through the 8237 mode register. For four
  descending bytes starting at offset 2 the required offsets are 2, 1,
  0 and FFFFh. XP splits one byte early. X12009 keeps offset + 1.
  The XP memory-to-device loop increments the guest address and backs
  into storage before the device buffer. X12014 now differs only on XP
  line 994. The guest address decreases and the buffer advances. XP
  already does the right thing for device-to-memory byte writes.
* nt_sbdsp.c reads bytes through its own DSP path. Low-byte reads of the
  address and count ports call SbGetDMAPosition during playback. The
  argument is a channel number in SbReinitialize. Channel 1 maps to ports
  2/3 and channel 3 to 6/7. XP compares the address port to the channel
  and the count port to channel + 2. The latter happens to match D1.
* nt_vdd.c exports VDDRequestDMA, ordinal 63. The unmasked channel exits
  early there. The masked channel cannot move data in dma_request.
  Link map checks identified nt_vdd.obj and at_dma.obj in the control.
  Seven non-cascade channels times two masks, directions and address
  modes gave 56 requests. With count 6 and four requested units, 2744
  checks of registers, device buffers and guest memory passed unchanged.
  A reported count cannot establish transferred data. VDDQueryDMA and
  VDDSetDMA expose controller state to a VDD managing its own data.
  Revisit high-channel support before enabling any actual consumer.

## SoftPC comparison

Read-only recheck at aa91c3f3. The peer at_dma.c is unchanged since
540adadc. Compare executable lines independently of diagnostic numbering.

| Point | XP line | NTVDM64 line | SoftPC line | Disposition |
| --- | --- | --- | --- | --- |
| X12006 | 191 | 185 | 185 | Same address port decode |
| X12007 | 220 | 213 | 213 | Peer keeps XP channel + 2 for fixed D1 |
| X12009 | 729 | 699 | 699 | Same inclusive first segment |
| X12014 | 994 | 933 | 927 | Same descending guest and ascending device |

SoftPC nt_sb.c line 282 assigns VSB_DMA_CHANNEL, fixed to 1 in
sndblst.h line 21. Its count port is 3. NTVDM64 nt_sb.c line 891
accepts the BLASTER D setting. For D3, channel + 2 selects 5 instead
of 7. Retain channel decoding for both port types. This comparison
does not claim a D3 playback run on SoftPC.

XP SP1 dos/command/cmdmisc.c line 92 and NTVDM64 line 94 both pass
BLASTER to SbReinitialize. Both nt_sb.c files accept D at line 891.
In the standard PC arm XP at_dma.c uses (port - DMA_CH0_COUNT) / 2
to index current_count but uses channel + 2 to decide when to refresh
it. Reading port 7 selects the correct D3 register without refreshing
it. NTVDM64 applies that same index to the refresh check. The XP
behavioral control ran under NTVDM64 with the XP comparison restored.
No original XP OS run was performed.

## Negative controls

Use the unmodified ccpu-dma-transfer fixture with each substituted
at_dma object in the x86 worker link. Each run made 2032 checks.
Restoring XP byte helpers with corrected guest read direction failed
156 checks across 42 direct descending WORD scenarios on channels 5, 6
and 7. The prior fixes were introduced by 8c169c1ff and 8eb53a3f5.
Restoring the XP count test as well failed 160. Restoring both port
comparisons failed 164. Restoring only the split count on top of the
four-point prototype failed 275. Channel 2 alone failed seven scenarios,
including offsets 0, 1 and 2 in both directions. A fifth-point dedicated WORD loop
passed all 2032 but duplicated transfer dispatch without a live device.
Discarded that prototype. Prior [P148](t495-s17-p148.md) separately
measured the uncorrected XP read loop.

The revised fixture keeps both directions for bytes and forward WORDs.
For all 42 descending WORD scenarios it calls the real public entry
with each mask setting and verifies unchanged controller position,
guest bytes, device bytes and guards. Direct internal reverse WORDs
lose lane ordering. This is a known limitation of those private calls.

## DOS playback

Build a temporary variant of dos_audio_probe.asm. Keep its 8000-byte
8 kHz transfer and both interrupt checks. Program channel, mask, page
and address/count ports together. Poll one register pair per run after
DSP start, clearing the flip-flop before each two-byte read. Use a
private copy of AUTOEXEC.NT for D3. A process environment override alone
left D1 selected and D3 completion absent. The unmodified default D1
and explicit D1 runs agreed. No installed settings changed.

| Control | Address during playback | Count during playback |
| --- | --- | --- |
| Baseline D1 and D3 | Advances from 0 | Descends from 7999 |
| XP address comparison | Only 0 and 8000 on both | Tested separately |
| XP count comparison | Tested separately | D1 advances, D3 has no intermediate position |
| Four retained differences | See release samples | Both descend |

The old D3 count trace WINNT-D31a ends at FF08h, possibly a split
read across the interrupt. Only intermediate progression is established
for that trace. The published pkg-D31a ends at FFFFh.

The XP port controls still delivered the completion interrupt. The
observed defect is stale intermediate position. No audible regression
is inferred from the polling results.

## Mirror accounting

Whole file at_dma.c, one different file before and after, zero identical.
The same baseline applies to both the preceding delivery and this review.
Compare XP and tracked LF bytes with terminators using SequenceMatcher
with autojunk disabled. Exclude only the 15 paired unsupported arm
bodies and replacement errors. Count diagnostic lines. One file reviewed,
none remaining, 25 to 18 blocks, +32/-16 to +18/-4, 48 to 22 lines.
All 15 errors remain. Removing redundant lines 990 and 997 leaves 14
diagnostic lines and preserves XP numbering. Git production +13/-15.

Against the [historical functional scope](t495-s17-p192-scope.csv),
11 to 4 points and +16/-16 to +4/-4. Restore X12004, X12005, X11478
call, X12010, X12011, X12012 and X12013. Retain X12006, X12007 and
X12009, minimize X12014. No undecided points. The [main register](t485-s1/s22-points.csv)
and [remaining differences](t485-s1/s22-pending-decisions.csv) keep
X11478 solely for line 955. X12015 disappears with line 997.
Historical register IDs retired in full are X12004, X12005, X12010,
X12011, X12012, X12013 and X12015.
The two private helpers return to three arguments with one byte loop
each. No new production branch, state, allocation or provider.

## Release and self-review

[Measurements and gate results](t499-s6-results.json) identify the
cached full build and published package 7C299D25-8C54-4E7D-BB51-89EA4A109480.
All 13 SHA-256 values agree across the test package, assets/release
and O:/WINNT/system32. Both manifests agree with the staged manifest.
Full passed 38/38 including the audited unit checkpoint of 1076 runs.
The checkpoint lists 200 cases outside its selection. Both CPU profiles
passed 2368 DMA checks each. Four published playback runs showed 18
distinct successive positions each and received completion interrupts.

Architecture keeps controller ownership and the public VDD interface.
Complexity decreases by removing the width parameter and unit stride
from both private helpers. No additional defensive path. File boundaries
unchanged. Size falls two production lines, with 18 test lines added.
Register tests set the sound channel to 0 through 3 and read all eight
channels. Only D1 and D3 had DOS playback runs. Channel 2 is normally
assigned to floppy DMA and 4 is the cascade channel.
Playback polling verifies behavior only. No throughput claim.
