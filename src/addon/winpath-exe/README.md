# WINPATH.EXE

Windows 3.0, 3.1, 3.2 and Windows 95 offline directory migration coordinator. Build with
`build.cmd output-exe`; omit the argument to publish the complete addon set
through the common manifest-owned publisher. Build products stay in the stable
addon cache. `WINPATH.EXE` invokes INI.EXE, PIF.EXE, GRP.EXE, LNK.EXE and
REG.EXE from its own directory; it never searches PATH for format tools.

`apply 30|31|32|95 ROOT [--codepage N]` prepares changed files, records a journal
under ROOT\.WINPATH, and installs candidates. `undo 30|31|32|95 ROOT` checks current
and original hashes before restoring. `discover 30|31|32|95 ROOT [--codepage N]` reports the proven
Program Manager root, or Windows 95's registered SystemRoot from SYSTEM.DAT.
It does not assume the host directory is the guest installation path.
`relocate-file FILE OLD NEW` applies migration policy to
one PIF, GRP or LNK using explicit field reads and writes; it is for callers
that own their own rollback. Input originals are never modified in place by a
format-specific root-replacement command.

WINPATH and its format tools are published through the addon manifest in
`assets/release`. Isolated format and apply/undo checks passed; see the
[delivery evidence](../../../docs/etc/evidence/addon-format-tools-audit.md).
This does not establish Windows boot acceptance after every migration. WINPATH
enumerates registry values in bounded pages and submits explicit changes to
the sibling [generic REG tool](../tools-exe/reg/README.md). Tests must use
isolated owned copies.

The 30, 31 and 32 selectors share the existing Windows 3.x INI/Program Manager
path discovery and REG.DAT handling; 95 retains its separate registry path.
The journal records the selected version for the matching undo operation.
`tools/win-path` accepts the version explicitly. The additional 30/32
command-line selectors do not establish installation/boot acceptance for
those versions.
