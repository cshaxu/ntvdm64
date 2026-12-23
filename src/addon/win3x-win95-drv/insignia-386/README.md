# INSIGNIA.386

This project-authored static VxD connects enhanced Windows to NTVDM's
original NIDDB service. It implements the subset below. It does not
provide the historical display selector protocol or a callable VxD API.
See the [S40 audit and validation](../../../../docs/etc/evidence/t513-s40.md).

## Ownership

* Real initialization resolves NetCDS through NTDOS AH=52h and passes
  its V86 address in EDX to DDB reference data. Device_Init registers
  that 71-byte buffer and the 04ACh identity byte as ALWAYS_Field items.
  Avoid re-entering DOS during protected-mode initialization.
* Sys_Critical_Init gives VMD a shared paragraph-aligned V86 callback.
  INT 2Fh AX=1607h BX=000Ch queries instancing at CX=0 or obtains AX=0
  and DS:SI at CX=1. The callback invokes the existing BOP BF then RETF.
  Win3.1 normally selects mouse=*vmd. No additional device line is required.
* B1/3 initializes the system VM. Create_VM uses B1/9 before BIOS work.
  Clear inherited registration first. Success publishes identity 0–79
  at CB_High_Linear+04ACh. The control-block bit owns one B1/0Bh
  retirement. Original virtual.c owns the snapshots and device state.
  Exit and reboot both use B1/17h because no VDD page marks are used.
  MLTITASK owns scheduling separately.

## ABI references

The original review used DOS 6 smartdrv/sdvxd/vmm.inc (SHA256
`28BD6EDABA10434DFCAD26BFCDAB8DBD1A3CC28100CD6910C67397D8C05F92E9`)
for control messages, VMM ordinals, descriptors and client offsets,
and emm386/lhvxd/loadhi.asm for the cdecl instance service argument order.
VMD queries follow the Windows 3.0 DDK Virtual Device Adaptation Guide,
chapters 19 and 21. Retail WIN386.EXE (SHA256
`C67E667E25E91C65EFB5ACDDEC437DA8B586037DA7DE502228CA8FBD806CF3F8`)
VMD initialization offsets EE/F5 confirm DS:SI. These are historical
ABI references only. None is a build input.

Build with `tools\build-addon.cmd insignia`. Publish through
`tools\publish-addons.cmd` to assets/release. The instruction fixture
and installed Windows checks cover different contracts.
