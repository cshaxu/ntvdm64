# Windows 2.03 INT33 mouse bridge

Independently authored NE container around the shared mouse101 routines.
Build with `tools\build-addon.cmd mouse203`; the installation tool consumes
only the published assets/release/MOUSE203.DRV.

Win2 Setup requires the NE header at offset 1024 and an empty resource table
whose offset equals the resident-name table. The Win2 variant is one resident
code segment, no automatic data segment, and three movable export entries:
Inquire(1), Enable(2), Disable(3). All persistent state is explicitly CS-relative.
Its Pascal entry frames preserve DS without asking the Win2 loader to rewrite
a redundant automatic-DS prolog. The Win1.01 variant's emitted bytes are unchanged.

Movement, button translation, callback ownership and cleanup reuse mouse101.
There is no new IRQ, hardware, polling or mouse state machine. Windows draws
the arrow; the existing NTVDM INT33 provider owns the input and callback.
No original Microsoft source is copied into this driver. Original driver and
kernel bytes were inspected only to establish the NE/container and calling ABI.

The shared mock and real-provider tests are reused by the `mouse203-tests`
target; they remain test programs, never installation materials. Windows 2.03
installation and real menu/application interaction are additionally required;
standalone driver tests alone do not validate the Windows loader contract.
