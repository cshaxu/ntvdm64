# Proposal — NTVDM64.386 DOS takeover opt-in

Owner admission reopens T492 at S6 after the [script migration closure](../history/m0-t492-closure.md).
This stage establishes feasibility and verifies the proposed boundary before a product change.

## Required behavior

- In Windows 3.1 enhanced mode and Win95, with the driver loaded and DOSONLY=0,
  the default bridge admits only native PE32 and PE32+ console executables.
  Direct DOS COM and MZ programs use the ordinary COMMAND/DOS path, with
  execution in the existing VDM worker. The ordinary dispatch may still use
  Run16 to route re-entry.
- Enabling `enable-dos16` restores the current driver's text-command
  admission behavior. DOSONLY=1 keeps its guest execution policy.
- Standard mode, original guest binaries, INSIGNIA, and the driver-absent
  path are outside the change. No new Setup prompt is required.

## Source findings

`MS_bop_4` in `nt_bop.c` offers the service to
`mvdm_vm_command_enter` before calling the ordinary `CmdDispatch`.
The current entry offers services 08h and 0Ah from V86 to the registered far
callback without testing image kind. The add-on's `command_return` captures
directory and screen state and installs mouse handling before operation 11
submits the bridge request. Operation 12 can report re-entry after submission.
The policy belongs before a bridge token and host job are created. A declined
request must use ordinary dispatch with its original command and register state.

The driver initializes once via the VMM and registers its callback through
operation 15. Both VMM interface references expose `Get_Profile_Boolean`.
Use `[386Enh]` setting `enable-dos16=1` as the initial configuration
proposal. Inline arguments on `device=` have no demonstrated parser or ABI in
this driver. Verify the Boolean service contract and actual option behavior on
both guests. The current registration treats its high word as reserved.
An implementation must define the current/old host-driver pairing and
avoid silently changing the behavior of an existing released pair.

Resolve the actual requested image in the originating VM's DOS path and
directory context, using the existing guest application resolver and the same
host image metadata used by Run16. Admit the Windows console subsystem on
both supported PE widths. A batch file, builtin, GUI image, or ambiguous
COMMAND wrapper may continue through the ordinary path. The PE type of an
outer `CMD.EXE /C` by itself says nothing about the inner payload.
Confirm whether the necessary originating context is available before the
far callback. If it requires the VMM-bound callback, make the policy decision
synchronously before switching ownership to the bridge and prove the real
ordinary continuation. Never fabricate a carry flag or an exit result.

## Acceptance

On private Win3.1 enhanced and Win95 copies, compare driver absent, installed
default, and installed opt-in with DOSONLY=0. Check COM and MZ programs,
native x86 and x64 console programs, and a DOSONLY=1 control. Correlate
original VM plus worker PID, bridge token presence and real completion.
Include concurrent DOS windows and one nonzero native exit. Verify the
exact original continuation on a declined request. Use CMD/native probes
and existing integration facilities, with no changes to the original guest.
Document remaining implementation or ABI questions before product delivery.
