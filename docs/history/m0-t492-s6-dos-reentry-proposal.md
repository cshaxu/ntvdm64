# Proposal — NTVDM64.386 DOS takeover opt-in

Owner admission reopens T492 at S6 after the [script migration closure](../history/m0-t492-closure.md).
The owner subsequently approved implementing DOS re-entry first and deferred
the configuration option. The historical option design below remains a
reference. The current candidate only declines the driver callback for a
confirmed DOS image.

The candidate uses the live V86 COMMAND tail, read without changing its CR.
An ASCII, explicit drive-rooted path on a non-private drive can be identified
without relying on either launch path's working directory. Other inputs
retain the existing callback behavior. Bare names, relative paths, PATH
hits and private drive aliases require evidence of equivalent resolution
before the admission boundary can be extended. COMMAND admission calls the
same `OpenNtBaseGetBinaryTypeW` implementation as Run16 through the existing
COMMAND provider. NTSRV and Run16 keep their worker selection and launch
contracts. The current isolated package
`A656F499-E4BB-4E2E-BC75-667017767AEC` passed the Win3.1 enhanced,
DOSONLY=0, driver-on qualified DOS witness. Run16 PID 2404 was created
by worker PID 35648, which remained the only worker while the program
ran. The rebuilt worker, COMMAND ingress and capture fixtures, and the
original classifier format fixture passed. Both production link maps
resolve the classifier to `opennt-base-client:classifier.obj`.
The result is under `build/t492-s6-command-gate/win31-shared-classifier`.

Earlier candidate evidence (before switching to the shared classifier):
cached host build, COMMAND ingress, and read-only capture
tests passed. The isolated package `731B0DF1-6A1F-49B2-8B34-07C73C07A081`
ran a qualified DOS command in the original worker with the Win3.1 enhanced
multitask driver loaded. The controller observed Run16, one unchanged worker
PID while the child held, and normal DOS and Windows return. The Win3.1
native CMD witness also completed with its nonblocking heartbeat. All 14
existing Win3.1 controls passed. In the additional qualified-path control
without the driver, both the candidate and released package reused their
original worker. Heartbeat growth occurred during the released package's
sample and only after release in the candidate's sample. The two runs do
not establish a reproducible scheduling result for that extra control.
The Win95 candidate exited with code 255 before the DOS test reached its
witness, including the driver-on retry after the shared build collision
was removed. The published control exited with 255 without the driver and
timed out with the driver. The driver-on startup difference is unattributed.
Independent Console capability and VM-ID instrumentation and the
specialized Win95 re-entry witness remain pending.
[Full verification](../etc/evidence/t492-s1/s6-full-verification.json) passed
36/36 against package `258192CF-7BA4-49C3-B862-237DDA905369`, published
to both host destinations with matching hashes. The Win95 Full desktop gate
passed including the DOS window/fullscreen round trip. The candidate results are under
`build/t492-s6-command-gate`.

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
<!-- The owner accepted host-side DOS re-entry. The driver opt-in was deferred. -->
