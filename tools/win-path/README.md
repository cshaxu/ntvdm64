# Windows directory migration

`APPLY.CMD VERSION ROOT [CODEPAGE]` invokes the released WINPATH tool.
`UNAPPLY.CMD VERSION ROOT` restores a migration. VERSION is 30, 31, 32 or
95; omit arguments to enter the version and root interactively. Supply the
guest ANSI codepage when it differs from the host default. Undo uses the
codepage and version recorded by apply and refuses a mismatched version.

WINPATH invokes sibling INI, PIF, GRP, LNK and REG format tools from
`assets/release/addon.tools`. It prepares changed files before installation and records
a journal and originals in ROOT\.WINPATH. Undo checks both the installed
files and originals, refusing to overwrite subsequent edits. Keep the
journal until recovery is no longer required.

The 30, 31 and 95 paths have isolated copied-installation coverage. The 32
selector and CP936 registry handling have derived-sample coverage; a real
Windows 3.2 installation remains to be tested. Windows 98 is not yet a
supported selector. These checks do not establish Windows boot acceptance
after every migration.
