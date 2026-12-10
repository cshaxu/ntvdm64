# T495 S5 P7 short-name replacement

## Cause and scope

The isolated Win98 installer failed to save Default.sfc during system
configuration. Native directory enumeration showed the backup Default.sf0
still holding the DEFAULT.SFC short alias. The new SFC3196.TMP was a separate
file. File IDs confirmed that Default.sfc still selected the old backup.
The addon explicitly restored that obsolete name after rename.

LFNCMP95.DLL now validates the target with the existing Windows 8.3 API.
A valid short target is its own DOS name: native rename proceeds without
reinstating the source alias. Long targets retain the existing alias and
rollback contract. No filename or system-version special case is added.
No host, original guest or mirror changes: non-error delta zero points/lines.

## Verification

The [receipt](t495-s5-lfn-rename.json) records identities and actual results.
The same native dispatch fixture fails with P6's DLL and passes with P7's
published DLL for backup-and-replace. Existing long-name alias, rollback,
handle-count, namespace, search and ownership cases still pass. All 26 addon
unit groups pass in 32.115 seconds including cached build.

Published addons passed isolated Win95 desktop, driver, LFN read/write, volume,
WAV/MIDI, window/fullscreen and approved exit1 checks. Publication used
tools/publish-addons.cmd to assets/release only. User installations, O:/WINNT
and winnt.zip were not changed. Two initial test launches stopped because
the evidence parent was absent; both passed after creating it. Those launch
errors are not counted as executed tests.

## Remaining work

The new Win98 isolated installation saved a 70,668-byte Default.sfc without
the former error and continued system configuration. Its host
still includes build-only diagnostic candidates, so this is not final product
acceptance. No claim that configuration alone completes Setup is made. S5
remains open until installation and final desktop validation succeed.
