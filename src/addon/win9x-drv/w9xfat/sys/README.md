# FATCMP95 guest disk bridge

`w9xfat.asm` produces **W9XFAT.SYS**, an independently authored CONFIG.NT
character device. It owns the guest INT13, INT25/26 and real-mode forwarding
boundary; the [host VDD](../dll/README.md) owns the virtual disk view.
The existing BOP58 registration, FatInit/FatDispatch exports and request ABI
are unchanged. The SYS registers `W9XFAT.DLL`, not a host product component.

Build independently with `tools\build-addon.cmd w9xfat-sys`, or build the
pair with `tools\build-addon.cmd w9xfat`. Install the SYS via DEVICE in
CONFIG.NT and put the matching DLL on the worker's DLL search path. A missing
backend leaves the driver resident rejecting raw requests; it never falls
back to a real host disk. Duplicate installation is rejected.

Both products publish only to `assets/release`, with separate component IDs
and source/tool receipts in `addon-manifest.json`. They are excluded from
`O:\WINNT` and `assets/winnt.zip`. The win95-setup tools copy the pair to the
selected installation PATCH directory and load W9XFAT.SYS in both phases.
Existing installed FATADD pairs are not edited by this source reorganization.

Run `tools\build-addon.cmd w9xfat-tests` for the DLL contract fixture;
the maintained addon instruction tests cover SYS initialization, duplicate
refusal and failure behavior. See the host component for disk limitations.

The INT21 AX=7302h fallback recognizes NTDOS's unsupported-call result
AX=7300h independently of the caller buffer. Original NTDOS BadCall clears AL
and preserves the interrupt flags; it does not initialize that buffer.
A clear-carry unsupported result becomes AX=1/CF=1 so the caller can use the
standard DPB query. Real predecessor errors and successful results are preserved;
other INT21 requests still chain unchanged. No DOS or guest Windows bytes change.
