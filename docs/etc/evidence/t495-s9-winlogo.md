# T495 S9: native boot-artwork deployment

## Question, inputs and boundary

SETUP did not deploy LOGO.SYS although WIN already supported /LOGO. COMPAT95
also required an exact129078-byte BMP, rejecting the supplied Win98 original
with two trailing bytes. Baseline c86e82fbf, host package FC337648, remained
unchanged. Owner-supplied Win95/Win98 media was read-only, with adjacent original
CAB backups used to create isolated source copies. Existing owner installations
and media were not updated in this delivery. No original guest was modified or
rebuilt. This is addon/tool-only work, zero non-error mirror points/lines.

## Design and provenance

src/addon/tools-exe/winlogo owns WINLOGO.EXE. It ports the existing admitted
MIT DS decoder, retains its license/provenance and replaces the old JavaScript
decoder with an identity-checking test wrapper. There is one maintained decoder.
Input is read-only; output uses CREATE_NEW. The tool scans and validates block
chains rather than selecting by release hash or a fixed offset. It bounds
input/output, rejects invalid distances/lengths and ambiguous valid bitmaps,
and retains original decoded bytes. It contains no Microsoft code or artwork.

APPLY calls assets/release/winlogo.exe on original WINBOOT.SYS in the already
expanded catalogue CAB chain. Repeated media copies must yield equal artwork.
SETUP copies media PATCH/LOGO.SYS into the explicitly supplied Windows/PATCH.
WIN reuses its existing explicit guest /LOGO path. UNAPPLY removes generated
media artwork and restores cabinets while preserving unrelated PATCH files.
No installed boot-volume guessing, new prompt, interpreter or original IO.SYS
modification is involved. Native tool/driver publication is assets/release only;
artwork stays local to supplied media/isolated copies, outside release assets.

COMPAT95 validates required palette/pixel extents against actual and declared
BMP lengths, permits trailing bytes, and rejects inconsistent format fields.
The renderer reads only the original palette and320x400 pixels; timing and
mode-handoff implementation are unchanged. This supports the supplied Win95
and first-release Win98 media, not every possible bitmap or OEM edition.

## Verification

[Combined receipt](t495-s9-winlogo/result.json) identifies the final tool,
driver and extracted original artwork. Win95:129078 bytes, D955E60E...;
Win98:129080 bytes,7F8208C2.... Both match the independently checked outputs.
Cached builds and transactional addon publication pass. Adding the DOS test
target later changes build receipts only, not the already tested tool/driver
bytes; final publication retains those exact identities.

The complete [33-group addon suite](t495-s9-winlogo/addon-units.json) passes.
It includes17 native extraction/rejection cases and14 real-instruction BMP
validation cases. Native tests cover all three backreference distances,
markers, literal data, truncation, ambiguity, invalid headers and existing
output/input preservation. The first synthetic encoder allowed an unsupported
513-byte match; correcting it to the format's512-byte maximum fixed the fixture,
without changing the production decoder.

[Four published DOS sessions](t495-s9-winlogo/dos-runtime.json) test both real
artworks and invalid/truncated files. Both valid images render and perform two
observed palette rotations, preserving the first236 entries; after a BIOS mode
change, frame counters stop and both original interrupt vectors are restored.
Invalid images render nothing, do not animate and preserve vectors. All four
programs return0. The bounded wait belongs only to the authored test probe;
Windows startup has no new delay.

[Win95 media](t495-s9-winlogo/media95.json) verifies1968 members and
[Win98 media](t495-s9-winlogo/media98.json) verifies5584, including native-only
APPLY/UNAPPLY, original compressed streams, catalogue metadata, artwork identity,
corrupt-backup refusal and unrelated-file preservation. Original source hashes
remain equal. [Setup profiles](t495-s9-winlogo/setup-profile.json),
[installed LFN](t495-s9-winlogo/installed-lfn.json) and
[launch profiles](t495-s9-winlogo/launch-profiles.json) pass with the deployed
logo and explicit host/guest paths.

Actual isolated [Win95](t495-s9-winlogo/win95-logo.png) and
[Win98](t495-s9-winlogo/win98-logo.png) launches display the original pixels at640x400;
all RGB pixels match the BMP palette after the expected six-bit DAC conversion.
Both then create the real Shell_TrayWnd and Progman windows, recorded by the
unchanged authored desktop witness. Win95 returns255 after guest Restart.
Win98 reaches its original [safe-power-off screen](t495-s9-winlogo/win98-safe-off.png) after the witness requests
shutdown; the owned host processes are then retired. The resulting cleanup
exit1223 is not presented as a natural guest return code.

The screen monitor initially stopped before a worker existed, and later stopped
checking COM dialogs once graphics appeared. Both were observation defects;
COM1/2/4 prompts were inspected and ignored as authorized, without product
changes. Each full Windows run captured one exact-logo palette phase, so its
initial two-phase screen assertion was not a pass. Animation and vector cleanup
are instead established by the separate published DOS sessions above; this
separates screen display/desktop evidence from the stronger animation contract.

Necessary runners, screenshots, result records and build/publication logs are
retained beside this report. Owned S9 build output and the four isolated
O:/tmp/s9media95, s9media98, s9logo95 and s9logo98 copies were removed after
checking process quiescence and exact paths. Persistent compiler caches and
other tasks' output were preserved. This delivery does not rerun first-stage
Setup or host Full and does not update the owner's O:/pwin98 or installed
Windows directories.
