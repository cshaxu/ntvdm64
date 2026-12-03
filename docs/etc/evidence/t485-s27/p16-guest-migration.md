# P16 three approved XP media originals

During the initial media-edit phase, only assets/winnt.zip and three records plus archive SHA in
assets/winnt-guest-manifest.json were changed. No source, installed user
configuration, guest binary editing or rebuilding, publication, build or
runtime test was performed. Parent owns the delivery sequence.

The exact media path/hash, compressed-member hashes, expanded original hashes
and sizes are in result.json. Extraction provenance is the preceding
parallel-guest-provenance evidence: ISO9660 exact I386 members expanded by
Windows expand.exe, no reconstructed configuration content.

Old ZIP and manifest are preserved here as winnt.before.zip and
winnt-guest-manifest.before.json. winnt.after.zip duplicates the completed
new archive. All 75 file names and their order remain; all other72 file bytes
match exactly. There are also3 unchanged directory entries, so actual central
directory entries total78. Initial assertion counted directories as files;
it failed before any maintained file write and was corrected to check both
75 files and78 total entries. Every entry's original metadata was supplied to
the zip writer, archive comment retained; recompression is not a claim of
unchanged compressed-byte representation. The manifest retains its original
LF and all unrelated fields/records.

Effective differences: original SP3 AUTOEXEC adds BLASTER=A220 I5 D1 P330 T3;
CONFIG raises FILES20 to40; EGA.CPI is the exact original SP3 resource. No
project-private PROMPT/COMSPEC/path or launcher configuration was discarded.
See parallel-guest-provenance/review.md for consumer proof and minimum tests.

Archive SHA256:
4f3543aa121bf8fb8d5e18b1cabca167fb5abe818d7cdf6afb96119d81f903d3.

No existing dumpbin/SYSTEM.INI/other provenance field was changed in this
limited patch. No existing passing Full result is claimed for this new ZIP.

## Parent delivery

Cached full product build and dual publication completed successfully. All13
compiled component input hashes match P15; only the guest media changes.
The final isolated package contains the exact three original XP members.
Archive validation passes all75 members and the existing guest verifier passes
71 nonconfiguration/archive-host identities; configuration hashes were checked
separately rather than treating that verifier's configuration exclusion as proof.

The existing device-media runner now has an explicit defaults case using an
independent authored COM in the existing guest-api facility. With inherited
host BLASTER removed, actual original COMMAND reports A220 I5 D1 P330 T3.
The bounded read-only DOS List-of-Lists/SFT witness reports40 slots. Existing
SHARE, absent ANSI and loaded ANSI cases pass without changing their defaults.
The final-package DOS sound case passes original SB2 delayed IRQ, DMA output,
rendered tones, completion IRQ and normal exit. No original guest was rebuilt.

EGA.CPI is byte-verified original media. There is no current fixed production
CPI consumer proven by this task, so no unrelated console-font test is claimed
as CPI loading coverage. Existing installed user configuration was not replaced.
No Full rerun was performed: P15 remains historical evidence for unchanged host
code, while the targeted checks above cover these changed inputs and test code.
See [delivery receipt](p16-result.json) and [media identity](p16-guest-migration-result.json).
