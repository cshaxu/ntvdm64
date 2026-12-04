# Generic REG and WINPATH validation

This is the historical candidate record. Its REG, WINPATH and manifest hashes
are superseded by the final P27 publication and checks in
[P27 package and tool reconciliation](t485-s27/p27-package-tools.md).

Owner request: generic paginated registry enumeration, batched value updates,
and Windows 3.0/3.1/3.2 and Windows 95 path migration. The implementation is
offline and writes candidates; no guest kernel or original media is patched.

## Format evidence

The SHCC node representation was checked against read-only
`windows/core/advapi/win31io.h` in the local OpenNT reference and a local
Windows 3.1 REG.DAT sample (SHA-256
`C8D62846D64B27582237C2274AC2624C24243438822944DCDC83FFEE83200E3C`).
All 72 referenced string records in that sample use a two-byte heap owner
tag equal to twice the node index plus one; their lengths exclude a NUL.
The root, key, value, hash-chain and free-node references were checked.

Read-only inspection of that installation's SHELL.DLL (SHA-256
`667422428E0934D947C9B56D622CFFE6ACD576F8014CA3692D7639D5457044D6`)
shows the bucket lookup copies up to 39 encoded bytes, calls USER ordinal 431
(AnsiUpper), accumulates signed bytes into a 16-bit word and uses the
remainder plus one as the bucket. The independent implementation uses the
requested codepage and host Windows uppercase mapping. Historic guest language
tables may differ; real localized-guest acceptance remains necessary.

CREG interpretation follows the independently researched
[libcreg format description](https://github.com/libyal/libcreg/blob/main/documentation/Windows%209x%20Registry%20File%20(CREG)%20format.asciidoc).
It was checked against the local Windows 95 SYSTEM.DAT (SHA-256
`CE3A9D0509B87A23FC332852E6C757D19B039F09F8D5B868F082737331E37281`)
and USER.DAT (SHA-256
`9AF5C809EF498C9A7D34D1968997FCF6CFCDA605773866E6CAF08A9E7A75B907`).
That sample contains 4,192 and 403 values respectively; its data-block free
count includes the unused records rather than just zero-filled tail bytes.

## Candidate checks

Native addon build, using the main worktree, produced candidate REG.EXE
SHA-256 `FCA3C6227058BFAE4C008171013017E229BBFB37406143A7C2FFC0A94EAEFBB3`
and WINPATH.EXE
`25F8445B8AAAA81AF3ECDADA88666BA045EE25566F83E77658210B394C5E8D2C`.
Isolated tests under build/ exercise the actual candidate images:

- `test/addon/reg/verify.py`: real SHCC and both Win95 hives; page sizes
  17 and 256 give identical values; batch edits, value-type changes,
  binary data, stale and duplicate requests, existing outputs, invalid
  cursors, and exact no-op copies.
- `test/addon/reg/verify-shared.py`: shared SHCC strings, root values,
  empty values, node-table expansion, reuse, free chain and corrupt tags.
- `test/addon/reg/verify-hash.py`: long strings, the 39-byte limit, signed
  bytes, and CP932/CP936 examples.
- `test/addon/reg/verify-space.py` and `verify-large.py`: reclaiming and
  extending a full block's free record, and bounded output plus exact no-op
  copying for a 17,114,184-byte CREG.
- `test/addon/reg/verify-malformed.py`: 80 deterministic truncated or
  mutated samples of each format, without abnormal process termination.
- `test/addon/winpath/verify-registry.py`: 30/31/32 selectors against SHCC
  copies, exact undo, wrong-version rejection, a CP932 trail-byte case, and
  a derived CP936 Chinese path.
- `test/addon/winpath/verify-multisz.py`: REG_MULTI_SZ and REG_EXPAND_SZ
  path updates, while REG_BINARY bytes remain untouched.
- `test/addon/winpath/verify-link.py`: link fields and Unicode case matching.
- `test/addon/winpath/verify-win30.py`: copied Windows 3.0 installation
  migration and exact restoration.
- `test/addon/winpath/verify-packages.py`: actual Win31 and Win95 package
  entrypoints, explicit codepage, repeated apply rejection, edited-file undo
  rejection and exact restoration. Win95 checks SYSTEM.DAT SystemRoot and a
  USER.DAT path after apply.

The two WINPATH and REG candidate identities above were also tested together
with the published sibling INI/PIF/GRP/LNK utilities. A 128-value page walk
over the 4,192-value SYSTEM.DAT sample took approximately one second locally;
this is an observation, not a performance guarantee.

The real Windows 3.0 installation was not an OLE registry sample; 30 and 32
registration cases above use derived SHCC copies. Windows 3.2 and Windows 98
guest boot/consumer acceptance has not been performed. CREG blocks that
cannot fit an update within 64 KiB are rejected; creating new registry keys
or named values is outside the current generic update interface.

The canonical addon publisher generated a complete staging manifest and
artifacts. Its drivers, other utilities, metadata and corresponding hashes
were compared with the concurrently published release; only REG.EXE and
WINPATH.EXE differed. To avoid rewriting another session's driver files
during its guest tests, only those two images and the generated manifest
were installed. At that time, release hashes matched the candidate identities
above and addon-manifest.json SHA-256 was
`E56CB44CF8FBFD6327BAB5D1E9A2C7EBE3D1927683E59CE80BD3683C154214E3`.
