# MLTITASK.386

This static 386 VxD runs DOS VM command callbacks in the owning VMM context.
Enhanced Windows 3.x and Windows 9x profiles share the released image.
Standard mode does not use this bridge. INSIGNIA owns NIDDB, instanced CDS
and the VMD callback. Neither driver requires the other to load first.

## Build and selection

Use `tools\build-addon.cmd mltitask` and `tools\publish-addons.cmd`.
Only the retail driver goes into the release add-ons. Select it in the
guest 386Enh profile, once. Keep a single VMD selection in Win3.1.
Do not add a second VMD line to an existing mouse selection.
The [guest probes](../../../../test/integration/ntvdm64-386/README.md)
describe individual test modes. For diagnostic publication/wake requests
build `tools\build-addon.cmd mltitask-diagnostic` and pair the resulting
diagnostic image with the matching test worker. Never publish that image.

## Contracts

- [Entry and data](mltitask.asm) define a per-VM control block and a
  shared descriptor. [VM control](vm.inc) assigns a non-wrapping generation,
  retires the binding at VM_Not_Executeable and releases the remaining heap
  and semaphore at Destroy_VM. The IRQ handler drains to an empty queue
  before acknowledging its entry serial. It signals only live generations.
- [Commands](command.inc) consume a real far-call frame. They capture
  the current directory and code page, submit the snapshot and wait with
  virtual interrupts enabled. A wake can represent output or completion.
  Acknowledge the output ticket with its actual application status.
- [Input](input.inc) exchanges the per-VM INT33 callback temporarily.
  BIOS and VKD own translation. Only accepted words leave the BIOS ring.
  INT16 peeks and reads observe unread native keys after command completion.
- [Display](video.inc) uses the VM's V86 aperture, active page and VDD.
  The VIDEO trailer takes precedence over base cells. Unsupported styles
  fail before projection. Preserve both font banks, VGA registers, palette
  and cursor. No graphics-mode command admission is implied.

Ring-zero C4 C5 B2 consumes one service byte. ECX is preserved and EAX
returns status. Services 0–3 reserve, arm, snapshot and close the IRQ.
4–6 register, retire and drain. 7–8 submit and consume. 9–10 read and
acknowledge output. 11–13 deliver keys, return unread keys and deliver mouse.
Private device 7F80 is not a globally allocated ID. AX=0 returns 4E544D56h,
VM handle and generation. 1 returns the V86 API pointer, 2 waits, 3 signals,
4 counts live VMs, 5 queries IRQ status and 9 returns the command pointer.
Retail rejects 6 and 8. Only diagnostics implement those and B2 248/249.

## Provenance

Independently authored. VMM service numbers, client offsets, DDB and events
were checked against supplied `ms-dos-6/dev/smartdrv/sdvxd/vmm.inc` and
OpenNT-4.5 `nt/private/windows/inc16/vmm.h`. VPICD facts were checked against
`OpenNT-4.5/nt/private/os2/client/thunk/include/vpicd.inc` (SHA256
`2727EC5678B3A6085958D95542764526B25E518070473DCCD580334044DB5661`).
These remain read-only research inputs. See the
[original stage plan](../../../../docs/etc/operations/m0-t479-guest-bridge-plan.md)
and [rebuild evidence](../../../../docs/etc/evidence/t513-s41.md).
