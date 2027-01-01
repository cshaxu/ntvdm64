# Shared Setup helpers

## Early Windows PE launch profile

`ph16hlpr.cmd ROOT RUN16 [refresh]` is shared by Win1.01 and Win2.03.
APPLY copies it into the media PATCH. SETUP installs the same helper in
the Windows PATCH and registers PEHOOK16.EXE in WIN.INI. WIN.CMD uses
refresh to regenerate PEHOST.PIF for the selected runtime without editing WIN.INI.

## Guest driver configuration policy

`DRVCFG.CMD INPUT CANDIDATE INI.EXE install|select|remove ROOT SETTINGS`

`SETTINGS` is the package-owned ordered list `on=NAME;off=NAME`. Test preparation
supplies the driver names and desired states. Only the requested names
participate in the edit.

The script reads generic INI enumeration, selects exact leaf filenames in
`[386Enh] device` entries, and invokes generic INI writes by occurrence.
Install removes matching old entries and adds the desired ordered entries;
select requires one existing entry per driver and preserves its position;
remove removes only matching entries. Unrelated file bytes remain owned by
INI.EXE and are not reconstructed by CMD. Temporary candidates live in an
exclusively created directory beside CANDIDATE and are removed on return.
The original file is never changed; the package publishes the final candidate.

The script and the supplied native INI.EXE are the complete editing dependency.
It requires no PowerShell runtime and introduces no host or guest kernel edit.
