# Retire ntvdm64.ini and host-side private drive mapping

Admitted as [M0 T520 S1](../states/CURRENT.md) for audit and planning.
Implementation follows separate approval of the removal plan.

## S1 starting point

The production literal in [worker startup](../../src/ntvdm-exe/softpc/mvdm_standalone_worker.c)
leads from ntvdm_exe_connect_drives to compat_guest_fs_drives_open.
An error returns before the file provider and per-VM instances are initialized.
Audit those consumers separately from parsing the mapping. Removing the entire
startup function would also remove the execution service connection.

## Proposed outcome

An obsolete C drive mapping to a missing directory can abort worker startup
before COMMAND or Windows 1.01 Setup appears. Remove the worker's
`ntvdm64.ini` reader and private drive translation. Leave existing user
files untouched. Document that NTDOS will see ordinary host drives, including
the host C drive, even if an old configuration remains.

Trace consumers through compat, COMMAND, OEM, DEM and worker startup. Remove
mapping-only state, callbacks, bindings and disk overrides. Restore original
XP calls where equivalent to today's unconfigured behavior. Preserve per-VM
current directories, package lookup, OEM and long-name handling. Do not let
guest SUBST change host mappings or broaden raw disk access.

VDMBOOT and VDMFAT provide their own guest disks. Leave their implementation,
profiles, scripts and guest drive layout unchanged.

Retire only mapping-specific tests and fixtures. Preserve independent file,
NLS and launch coverage using isolated test directories. Verify startup with
an obsolete configuration, DOS and WOW launches, early Windows Setup and
multi-VM directory isolation. Report production size and C1 and C2 mirror
changes separately, targeting unchanged C1 and fewer C2 differences.
