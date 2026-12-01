# NTVDM mouse drivers

Two independently authored implementations share this directory.

| Source | Published image | Use |
| --- | --- | --- |
| mouse101.asm | MOUSE101.DRV | Win1.01, Win2.03, Win3.0 real mode and graphical Setup |
| mouse30.asm | MOUSE30.DRV | Win3.0/3.1 standard/enhanced modes and Win95 |

Build with tools/build-addon.cmd mouse101 or mouse30; publish through
 tools/publish-addons.cmd. The mouse101-tests and mouse30-tests targets build
independently authored probes. Setup packages consume assets/release only.

## Real-mode container

MOUSE101 uses the former MOUSE203 container and entry prologs: NE at 0x400,
movable export bundles, one CS-relative segment, and no automatic DS.
There is no separate MOUSE203 source, target or release. These bytes passed
Win1.01 installation, startup, mouse movement, menu clicks and normal exit
in an isolated copy (build/mouse203-win101/result.json). Win1.01 Setup embeds
this driver in WIN100.BIN; replacing a loose installed driver is insufficient.

## Contract

NASM emits a resident 16-bit NE with movable export bundles and no automatic DS library with Inquire, Enable and Disable
at ordinals1–3. There are no imports, hardware vectors, PIC operations or WOW
thunks. Original guest driver bytes are ABI evidence, not implementation.

Enable saves the Windows far event procedure, exchanges the old INT33 callback
for an empty callback, hides the DOS pointer once, then installs the bridge.
Repeated Enable replaces only the event procedure. Disable prevents delivery,
removes the bridge, balances its own hide and restores the old callback.
Missing-provider refusal does not mutate that state. No position, range,
ratio, motion-counter or full-state snapshot reset is performed.

The actual Win1.01 event consumer accepts movement bit0 with bit15 selecting
unsigned absolute BX/CX fractions0..65535. Button transition bits1/2 are left
down/up; bits3/4 are right down/up. DX is2 buttons. The bridge normalizes
INT33 CX/DX using the provider's current maximum coordinates, clamps endpoints
and avoids division by zero. It preserves registers, segments and flags and
returns with RETF to the existing provider continuation, not IRET. The callback
does not call file, allocation or UI APIs.

The rejected relative-counter/snapshot prototypes and original INT33 snapshot
checksum defect are retained in the linked evidence, not in this driver.


## Protected-mode driver

## Selected boundary

- Preserve NTVDM's real-mode INT33 provider and its existing IRQ/input owner.
  Windows draws the Windows arrow; this driver does not draw a DOS pointer.
- Win3.1 Inquire/Enable/Disable use protected-mode selectors. Do not treat a
  selector as a real segment or write mutable state through a code selector.
- Use DPMI simulated real interrupts for raw INT33 queries and preservation of
  the prior real-mode callback. DPMI0303 supplies the real-to-protected callback;
  register its real address through simulated INT33, not a protected selector
  through INT33/0Ch. Actual enhanced-mode reflection of the latter registered
  an invalid C000 address in the S6 failure witness.
- In enhanced mode the VMD instance query (INT2F 1607h, BX=0Ch, CX=0)
  selects callback lifetime. A provider with per-VM state retains the
  registration, as does the standard-mode provider. With a shared provider,
  the system VM's protected IRQ9 handler exchanges the registration around
  the previous handler and restores it on return. Each nested IRQ saves its
  own previous mask and address on the interrupted stack. The existing DOS
  provider owns event masks and PIC acknowledgement.
- Real-mode ES values are numeric SI/packet fields. Never load a returned
  real segment into protected ES. Only the protected register-image pointer
  uses ES; a real DPMI test caught and verified this correction.
- Do not rely on the OpenNT DOSX function20 reflector: dxintr.asm explicitly
  leaves exchange translation unimplemented. The retail DOSX/VMM contract
  still requires actual mode-specific runtime tests.
- Keep callbacks resident/fixed and preserve registers and the interrupted
  simulated-interrupt image. Cleanup restores the saved real-mode provider
  callback before freeing the DPMI callback, retaining failed releases
  for retry. Repeated Enable/Disable, cross-VM dispatch and normal cleanup remain
  explicit S6 acceptance obligations; a desktop movement alone is insufficient.
- Reuse the independently authored Win101 normalization/button principles,
  not its NE version or real-mode callback address. Verify Win3.1 event masks
  and actual USER consumption before claiming clicks work.

The retail Mouse8.20 ABI has Inquire1, Enable2, Disable3, MouseGetIntVect4,
optional control-panel/data/power exports5–7 and named WEP8. Whether optional
exports are required for this bridge is audited, not guessed. MouseGetIntVect
reports the selected NTVDM provider's INT71 (IRQ9 / legacy IRQ2), or -1
when absent. It does not install an IRQ handler or program the PIC. Returning
-1 merely because this bridge does not own the PIC hides the provider from
Windows enhanced-mode mouse virtualization. The WOW thunk is not a suitable
reference implementation for this enhanced-mode contract.

## Evidence and tests

Read-only retail NE/export inspection:
`test/observation/audit-win31-mouse.py --driver <MOUSE.DRV> --output <build-json>`.
Generated driver/probes belong below the active task build/ directory. Original
guest binaries remain unchanged; tests select authored addons on recoverable
installation copies. Enhanced mode loads the companion through SYSTEM.INI.

References: original source-shaped ABI comments in
`src/mvdm-guest/wow16/drivers/mouse/mouse.asm` and `mouse.def` (WOW thunks, not reused
as a DOS driver); original DPMI reflection in `src/mvdm-guest/dpmi/dxintr.asm` and
`dxint31.asm`; Microsoft DDK adaptation guide mouse contract and Microsoft
article Q74572. These are ABI evidence, not imported implementation.

## Shared container

One implementation and one release image serve Win3.0 standard/enhanced,
Win3.1 standard/enhanced and Win95. The NE header is at 0x400 and requires
Windows 3.0 (0x0300). Win3.0 rejected the former 0x40-header container.
Real-mode Windows and Setup use MOUSE101.DRV instead.
