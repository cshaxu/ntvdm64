# Windows 31 directory migration

`APPLY.CMD [installed-root] [codepage]` invokes the released `WINPATH.EXE apply 31`;
`UNAPPLY.CMD [installed-root]` invokes its `undo` operation. Omit the argument
to enter the root interactively. WINPATH uses sibling INI, PIF, GRP, LNK and
REG format tools in `assets/release`. Supply the guest ANSI codepage when it
differs from the host default; undo uses the codepage recorded by apply.
It performs migration offline; it does
not modify Windows kernel files.

Changed files are prepared before installation and recorded in the `.WINPATH`
transaction directory under the target root. Undo verifies installed and
original hashes before restoring; it refuses to overwrite subsequent edits.
Do not remove that directory until recovery is no longer required.

WINPATH and its format tools are published in `assets/release`. Isolated
apply/undo and format-preservation checks passed; see the
[delivery evidence](../../docs/etc/evidence/addon-format-tools-audit.md).
These checks do not establish Windows boot acceptance after every migration.
REG supplies paginated enumeration and batch value updates.
