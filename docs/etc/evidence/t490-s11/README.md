# T490 S11 — restore the runtime publication boundary

The owner explicitly rejected S10's O:/WINNT/packages publication and required
all published src/addon and tools products removed from O:/WINNT, including
prohibition in assets/winnt.zip. This correction supersedes prior addon/tool
dual-publication instructions. Host/guest publication remains unchanged.

## Findings and cleanup

- Deleted O:/WINNT/packages, containing the S10 win95-setup.zip. The directory
  and descendants were checked for reparse points before deletion.
- Inventoried the full runtime recursively against current addon/utility names,
  retired addon names and original archive hashes. Removed 57 identified
  addon/tool files, including historical evidence/test copies and two authored
  WIN.CMD launchers. Every selected file was hash-rechecked before removal;
  original guest matches were retained. The [deleted-file receipt](deleted.json)
  preserves paths and hashes, not a second runtime copy.
- Removed the independently identified VS DUMPBIN.EXE development utility.
- SYSTEM32/MOUSE.DRV was the authored addon, not the original guest file.
  Restored the original from the unchanged approved ZIP: 2032 bytes,
  SHA256 `2FA5611BB18EDD9C0F35E0A6B479B9D9DB17549AED811AB692BD79C3E899F890`.
- Repeated inventory found only three original MOUSE.DRV copies among the
  candidate names. No identified addon/tool product remains in that inventory.
  Unrelated user applications and historical research logs were not deleted.
- assets/winnt.zip is unchanged: all 73 file members match their guest-manifest
  hashes; none matches an addon binary. There are no setup scripts, PATCH or
  packages subtrees. Its hash remains
  `619E5CE541EF8EB06AA4FAF05FDD4CA5C8C273C3A22BCEE108440C776C6C234D`.

## Prevention and verification

EXECUTION now explicitly limits O:/WINNT and the guest archive to host/guest
contents. Setup entrypoints remain in tools; addon outputs remain in the
repository's assets/release for explicitly selected installation PATCH paths.
No tool/addon runtime double-publication requirement remains.

The addon publisher wrapper and generated publisher share the same CMD
destination check, rejecting O:/WINNT and all its descendants before build or
copy. The existing CMake generator was rerun successfully so the cached direct
publisher has the same check. No host or addon binary was rebuilt/published.

test/tools/build/Test-PublicationBoundary.ps1 passed eight destination cases, both
publisher entry guards, and all 73 guest archive member identities. It is also
wired into the existing Test-AddonPublication entry. The broader publication
suite and Full were not rerun for this destination-only change. Raw results
are in build/t490-s11; the compact [receipt](result.json) records the check.

No mirror, host ABI or original guest change. Mirror delta: 0 points / 0 lines.
Unrelated Win31 performance documents and their shared-index links are preserved
outside this commit. T490 remains open after this bounded S closes.
