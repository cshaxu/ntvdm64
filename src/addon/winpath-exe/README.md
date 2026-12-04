# WINPATH.EXE

Windows 3.1 and Windows 95 offline directory migration coordinator. Build with
`build.cmd output-exe`; omit the argument to publish the complete addon set
through the common manifest-owned publisher. Build products stay in the stable
addon cache. `WINPATH.EXE` invokes INI.EXE, PIF.EXE, GRP.EXE, LNK.EXE and
REG.EXE from its own directory; it never searches PATH for format tools.

`apply 31|95 ROOT [--codepage N]` prepares changed files, records a journal
under ROOT\.WINPATH, and installs candidates. `undo 31|95 ROOT` checks current
and original hashes before restoring. `discover 31 ROOT` reports the proven
Program Manager root. `relocate-file FILE OLD NEW` applies migration policy to
one PIF, GRP or LNK using explicit field reads and writes; it is for callers
that own their own rollback. Input originals are never modified in place by a
format-specific root-replacement command.

WINPATH and its format tools are published through the addon manifest in
`assets/release`. Isolated format and apply/undo checks passed; see the
[delivery evidence](../../../docs/etc/evidence/addon-format-tools-audit.md).
This does not establish Windows boot acceptance after every migration. REG
remains a bounded migration prototype; its general interface redesign is
deferred. Tests must use isolated owned copies.
