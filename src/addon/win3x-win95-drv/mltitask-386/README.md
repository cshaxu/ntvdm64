# MLTITASK guest VM bridge

This component owns the independently authored enhanced-mode guest bridge for
T479. It is not an imported Windows component or a hardware V86 monitor.

| Guest | Release artifact |
| --- | --- |
| Windows 3.1 enhanced mode | `assets/release/mltitask.386` |
| Windows 95 | `assets/release/mltitask.386` |

Both systems use the same statically loaded image and filename.
Build products and diagnostic probes belong under the active task's `build/`
directory. Publication copies validated artifacts to `assets/release/`, not
the host `system32` directory. Original guest binaries remain unchanged.

Retail 7F80 rejects selectors 6 and 8. The publication and wake probes
use the mltitask-diagnostic build paired with a test worker. Test-only operations
248 and 249 are absent from the product worker.

The worker accepts C4 C5 B2 followed by one service byte at ring zero.
CCPU advances EIP past all four bytes. ECX is preserved. EAX returns status.
Pair worker and driver when upgrading. The separate 7F80 AX=0 guest
identity remains 4E544D56h.

| Service | Action |
| --- | --- |
| 0, 1, 2, 3 | Reserve IRQ, register V86 callback and arm, snapshot serial, close |
| 4, 5, 6 | Register VM generation, retire it, take wake or acknowledge entry serial on empty |
| 7, 8 | Submit command, consume completion |
| 9, 10 | Query or read output by ticket, acknowledge actual guest application |
| 11, 12, 13 | BIOS key, unread key return, mouse |

## Current state

The S4 candidate uses NASM OMF and Open Watcom LE, with shared resident code
and data segments. Both systems use this one image; dynamic load/unload is not
supported. The addon manifest records the verified scope and outstanding limits.
Historical experimental drivers are comparison evidence, not build inputs.

The S5 candidate now registers the VMM callback with the host BOP entry
and admits independent54:08/0A requests. Win3.1 tests cover two actual native
commands in both exit orders, exact callback state, command-in-flight VM
retirement and actual VM handle reuse. The54:0A input is still test stimulus;
physical guest keyboard, full I/O and nested acceptance remain S6 obligations.
The Win3.1 candidate is published with those limits in addon-manifest.json.

The current candidate allocates VMM-owned per-VM control-block storage, assigns
a 64-bit generation at creation and invalidates execution at
`VM_Not_Executeable`. API operation zero exposes identity for isolated S4
verification only; operation one returns a VMM-allocated V86 callback address.
The callback accepts an actual guest far call and uses `Simulate_Far_Ret` to
return. It is not a post-BOP continuation, whose stack lacks that return frame.
Operation two waits on the caller VM's counted VMM semaphore; operation three
signals a live VMM handle with matching 64-bit generation. Neither operation
performs host RPC. Semaphore allocation belongs to VM creation and destruction
to `Destroy_VM`; `VM_Not_Executeable` first rejects admission. The current
Win3.1 probe proves two precompleted signals are consumed by two waits and a
stale generation is rejected. A second Win3.1 probe also blocks VM A while
VM B executes and signals A; the signal reports the original VMM blocked bit
and A's wait-entry state before delivery. Operation four counts executable
VMs using VMM's live inventory. The witness waits for the two DOS VMs to retire
before requesting Windows shutdown. This proves cross-VM wake and normal
retirement, not host IRQ notification or forced destruction. Other operations
fail in that verified candidate. The subsequent Win3.1-verified IRQ candidate adds
operation five to inspect the last physical notification and operation six to
publish an isolated-test doorbell. Its Device_Init reserves a host IRQ through
the signed BOP, registers VPICD, then arms delivery. The physical handler
drains wake identities, validates their VMM generation and signals the matching
semaphore before acknowledging the serial and physical EOI. Wake records are
not command results. System_Exit masks
and releases the reservation before restoring VPICD's default behavior.
The matching ten-component candidate passed actual PIC delivery on the
host-reserved IRQ 15: both DOS VMs observed a serial at least as new as their
publication, with zero notification errors and normal Windows exit. This
does not prove host task registration/completion or an off-CPU producer.
Device ID `7f80` is a temporary
isolated-test identity, not a claimed globally allocated device number. The
candidate is not automatically installed into general guest configurations.
Conflicting private API device IDs remain an unverified compatibility boundary
before general installation; S5 must not infer bridge identity from this ID
alone. IRQ reservation/ownership and rollback have the separate proofs below.

## Build and provenance

Run `tools\build-addon.cmd mltitask`
through the repository's owned background runner. Its stable cache receipts record source, tool and
output hashes. It neither downloads tools nor edits or installs guest files.

Code is independently authored. VMM service numbers, client-frame offsets,
DDB layout and control messages are ABI facts checked against the supplied
`ms-dos-6/dev/smartdrv/sdvxd/vmm.inc` and OpenNT-4.5
`nt/private/windows/inc16/vmm.h`; these files are read-only research inputs,
not build dependencies. `_Allocate_Device_CB_Area` uses the original C-call
stack convention and initialization-only lifetime. The existing guest VMM
owns allocation, scheduling and VM destruction; this add-on does not replace
those implementations. The Win3.1 and Win95 candidate separately passed two
concurrent DOS VM identity checks and 320 callback calls preserving stack,
EBP, EDI and the direction flag on each guest. Win3.1 normal retirement and
queued IRQ wait/wake pass, including an independent native-thread publisher
in a separate integration link. A test-only VxD also destroys a blocked DOS
VM through VMM Nuke_VM: the production retirement path removes its queued
wake and rejects a late publication for its old generation. Normal shutdown
is followed by test-only assertions that the IRQ reservation and EOI hook
can be acquired again. These assertions are not linked into the product.
The subsequent normal-package reuse witness creates a third DOS VM after
the first two retire, observes B's actual handle with generation 4 instead
of 2, rejects both old-generation wake APIs and consumes a valid new signal.
The actual initialization rollback witness rejects arm after IRQ/VPICD
acquisition; the driver closes the host resource and ceases exposing an API,
while Windows still starts and exits normally. This is one exercised failure
branch, not exhaustive VMM allocator injection. Win95 also passed a separate
two-VM signal-order witness: A had not finished before B signalled and did
finish afterwards. Two Win95 prompt VMs also opened and closed the native and
DOS editors, used mouse menus and saved contents with a diagnostic host. The
VMM blocked-status bit and Win95 normal-shutdown exit code remain unproved.

VPICD descriptor/service ABI is checked against the read-only Microsoft
1988--1990 `OpenNT-4.5/nt/private/os2/client/thunk/include/vpicd.inc`, SHA-256
`2727EC5678B3A6085958D95542764526B25E518070473DCCD580334044DB5661`.
It is research evidence, not an imported source or build dependency.

The [stage plan](../../../docs/etc/operations/m0-t479-guest-bridge-plan.md)
owns the implementation sequence and executable acceptance requirements.

The current Win3.1 text handoff selects the BIOS font banks before writing
each bank through a short V86 helper in the receiving VM. The helper saves and
restores the VGA registers it uses; the VMM receives its address as CX:EDX.
Two distinct banks in two VMs have been read back through the last glyph row;
that result alone does not establish every visible-mode transition.

## Win3.1 mouse integration candidate (T481 S3)

The paired authored drivers have distinct owners: INSIGNIA.386 supplies original
NIDDB VM lifetime and the VMD BOP BF callback contract; MLTITASK.386 temporarily
exchanges the VM's INT33 callback while its host command token is live. It
restores the previous callback on admission failure and command completion.
The host validates VM plus token before queuing copied text-cell mouse records.
No original guest binary is modified.

The isolated verified profile loads all three entries under `[386Enh]`:

```ini
device=*vmd
device=<addon-directory>\INSIGNIA.386
device=<addon-directory>\MLTITASK.386
```

Use a single entry for each driver. `mouse=*vmd` alone did not load VMD in the
observed profile. These are configuration requirements, not permission to
replace the original VMD or install addons in host system32. Addon publication
belongs only in assets/release. Current candidate test evidence and unresolved
qualification are tracked in the T481 working plan; this section does not
qualify Win95 or supersede the last published addon manifest.
## T490 S7 P3 cursor-neutral text transfer

Text capture and application no longer use BIOS cursor positioning to address
individual cells, nor hide the insertion cursor during that traversal. A
shared bounded transfer copies character/attribute words inside the selected
VM's V86 context, using its own BDA active-page offset and B000/B800 mapping.
It reuses the existing instanced scratch allocation; it does not read a host
alias of another VM's framebuffer. The VMM/VDD still owns guest mapping and
video writes. Capture preserves BIOS cursor state; application commits only
the requested final position and shape, including hidden cursors.

The text aperture and active page are checked before each transfer, chunks
fit the existing 8192-byte staging area, and a rejected capture frees its
owned heap. No new cursor state, queue, protocol or original guest patch.
The diagnostic scope and remaining manual acceptance are recorded in
`docs/etc/evidence/t490-s7/cursor-repair.md`; historical P1 hide/restore evidence
must not be read as complete acceptance of the disappearing-cursor report.
