# RMMCMP95

Independent static VxD for the registered original Win95 RMM.PDR on NTDOS.
Run `build.cmd` to build and publish to `assets/release` with its addon manifest.
An explicit `build.cmd <output-386>` builds and copies to that file instead.
Default publication uses the shared cached addon producer and publisher.
The Win95 launch package installs `device=<root>\PATCH\rmmcmp95.386` under
`[386Enh]`, independent of the NTVDM64 multitask selection.

## Contract

At Sys_Critical_Init the driver allocates 2560 bytes of paragraph-aligned
global V86 memory and hooks VMM Exec_Int through Hook_Device_Service. It
recognizes the original RMM's INT 2F/AX=0803 caller sequence by read-only
instruction comparisons, excluding relocated operands and the VMM-managed
service call bytes. The following INT 21/AH=52 is accepted only at its paired
return address in the same VM. Separate startup queries are described below. Unmatched calls chain.
The pairing is consumed after AH=52. No original executable instructions or
NTDOS metadata are written by this driver.

The view has an empty DDT, a terminating DPB and 26 zeroed 88-byte CDS entries.
Both ES:BX-relative and segment-only list accesses have valid DPB pointers.
RMM therefore sees no DOS7 block drives to register. This is an adapter for
NTDOS's file-backed environment, not an implementation of DOS7 raw disks.
VMM's ordinary service-call resolution and hook dispatch remain in use.

The validated original RMM is 13221 bytes, SHA256
`209F29406247807C4193BFC443661A003B69F9391C11BB0B4E4F8A60AEFBE2B0`.
This hash identifies the validated input; the current shared
tools/win95-setup/APPLY.CMD does not enforce an RMM.PDR hash allowlist.
WIN.CMD configures this VxD for both Win95 and Win98. At runtime the driver
uses the caller signature guard described above, not a whole-file hash check.
Configuration alone does not establish that the adapter matched a Win98 caller.
Other Win95 revisions, hot reload and raw block devices are outside the contract.
Allocation or service-hook failure rejects driver initialization.

## Directory-table consumers

NTDOS uses 71-byte current directory records on the measured profiles.
Windows 9x consumers that assume 88-byte records cannot enumerate those
records directly. During startup the driver locates IFS$HLP$ in the
bounded DOS device chain and checks its list pointer against NTDOS.
The last 80 bytes of the existing allocation hold a 64-byte copy of
the list prefix. Only the CDS pointer in the copy changes. IFSMGR
and two identified startup queries use the empty DOS7 table. At
Sys_VM_Init restore the IFS helper's pointer if still owned.

The driver leaves DOSMGR instance registration unchanged. See the
[Me investigation](../../../../docs/etc/evidence/t498-s10-me-cds.md)
for observations and scope.

## Diagnostics and validation

The standard INT 2F/1684 VxD API, device ID 7FE1h, returns EAX=`RMMC`,
EBX=0803 count, ECX=AH52 count, EDX=recognized first return address.
This private diagnostic ID is not a general registered device assignment.
The driver is static and its view lasts for the VMM session.

The [native RMM test](../../../../test/integration/win95-machine/README.md) builds and executes the
actual assembled instructions with mocked VMM services. The test checks valid queries,
wrong function/caller/VM, page boundaries, one-shot pairing, bounded data
and unchanged original instruction bytes.

The Win16 witness `test/integration/rmmcompat-witness.inc` is included by
`win31_startup_contract.asm` through `W31_EDITOR_ACTIONS`. Define
`RMM_WITNESS_PATH` to an owned output file. Its eight bytes are four words:
signature 4D52h, DDT count, list count and caller low word. Missing API gives
zeroes. Desktop success alone does not establish that the adapter ran.

See `docs/etc/evidence/rmm-original-driver.md` for runtime receipts and limits.
