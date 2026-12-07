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

## Source findings and recommended boundary

`MS_bop_4` in `nt_bop.c` offers the service to
`mvdm_vm_command_enter` before calling the ordinary `CmdDispatch`.
The current entry offers services 08h and 0Ah from V86 to the registered far
callback without testing image kind. The add-on's `command_return` captures
directory and screen state and installs mouse handling before operation 11
submits the bridge request. Operation 12 can report re-entry after submission.
The preferred decision point is the existing `mvdm_vm_command_enter`, before
`call_far`. Its zero return already reaches the original `CmdDispatch`.
The ordinary `cmdExec32` sets carry only after `GetNextVDMCommand` reports
a real re-entry command. In original COMMAND, that carry means fetch the
next VDM command. It alone cannot route an arbitrary DOS executable.
The existing `copy_guest_command` writes a NUL over the guest CR, and the
ordinary capture also claims a host context. A preflight must use bounded
read-only command/environment input and must not invoke either capture as-is.
No task token, screen or mouse ownership, or guest register change should be
caused by a declined request.

The driver initializes once via the VMM and registers its callback through
operation 15. Both VMM interface references expose `Get_Profile_Boolean`.
Use `[386Enh]` setting `enable-dos16=1` as the initial configuration
proposal. Inline arguments on `device=` have no demonstrated parser or ABI in
this driver. Verify the Boolean service contract and actual option behavior on
both guests. Registration 15 already sends a callback in EDX and zero in ESI.
Keep zero as the released unrestricted policy. Propose one explicit nonzero
PE-console-only mode using the existing registration. Save it with the callback
and clear both on reset. A previous host rejects the new nonzero mode with
its existing parameter check. Publish and identify the matching host/addon
pair. An incompatible mix must have an explicit failure result and must not
silently turn restricted mode into unrestricted mode.

Reuse the existing executable search order and the host image query used by
Run16. Mapped and unmapped paths must both classify the executable that the
launch will actually use. The mapped context provider already selects on the
CPU thread through NIDDB. The unmapped search still needs proof that the
directory and PATH at the early boundary match the originating VM. The
existing callback explicitly reads DOS AH=47 for its own directory, while the
unmapped `ntvdm_command_prepare_image` leaves image resolution to Run16.
A worker-wide Win32 current directory cannot stand in for the per-VM directory
without evidence. Reuse `common_native_image` or its same OS-query implementation
through a permitted owner boundary. Do not add a direct compat-to-common
dependency.

Service 08h with AH=1 is how the normal DOSONLY=0 prompt sends a line to the
host. The tail passed to Run16 contains the user target. It is not an already
classified `CMD.EXE /C` payload. Classify a direct, resolved executable from
that tail. GUI PE, DOS, Win16, batch files, builtins, and requests whose
target cannot be established use ordinary dispatch. Service 0Ah explicitly
asks for the host COMSPEC as its target. It can use the same PE-console rule
on that image. Do not infer the target of a separate shell command from the
subsystem of its shell. Opt-in keeps both current service behaviors.

Prove that pre-callback path resolution and actual launch select the same
target, including search precedence and private drive aliases. No separate
search policy, guest-directory cache or request queue is warranted. If
the early boundary lacks the authoritative directory, a valid redesign must
first demonstrate an unchanged return to ordinary dispatch from a live
V86 context. Do not call the ordinary handler against the protected callback
frame, replay the BOP without a bounded continuation, or classify in Run16
after a bridge token already exists.

## Acceptance

On private Win3.1 enhanced and Win95 copies, compare driver absent, installed
default, and installed opt-in with DOSONLY=0. Check COM and MZ programs,
native x86 and x64 console programs, and a DOSONLY=1 control. Correlate
original VM plus worker PID, bridge token presence and real completion.
Include two live DOS windows with different directories containing the same
unqualified name, PE console in one directory and DOS in the other. Include
mapped and unmapped drive profiles, a PATH hit, a quoted path, and one nonzero
native exit. A DOS decline must leave the original CR and registers intact
until ordinary dispatch, produce no bridge token, and execute in the original
worker. Include explicit COMSPEC, batch/builtin, native GUI, and an unmatched
or nonlaunchable image as controls. Test old-driver registration plus new-host
support, and false/true/missing profile values on each guest. Use CMD/native
probes and existing integration facilities, with no changes to the original
guest. No runtime test of the proposed policy has yet been run.
