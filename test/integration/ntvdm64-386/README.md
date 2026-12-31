# Shared enhanced-mode editor gate

L4 selects [Windows 3.x](../l4/editors.mjs) and L5 selects
[Windows 9x](../vdmboot/win9x-editors.mjs). Each owns its configuration,
startup and exit verdict. Both use [the shared editor protocol](windowed-editors.mjs)
with `--editor-version`, `--vdmboot-root`
and `--install-source` pointing to the full installed DOS disk. See the
[VDMBOOT test instructions](../vdmboot/README.md) and the common delivery
plan. The installed COMMAND.COM runs in two windows with the current
INSIGNIA and MLTITASK. The input path uses the private NTCON frontend,
including both menu actions and the initial and edited text in both
windows. Windows 3.0 requires two full-screen round trips and the other versions require one. The Win9x
case uses the ttyGrab client and verifies safe shutdown from LOGOS.SYS.

The six fixed controllers live in `assets/test/win16`. Refresh them with
`node src/addon/test/refresh.mjs VM30.EXE VM31.EXE VM32.EXE VM95.EXE VM98.EXE VMME.EXE`.
The normal runner binds the installation prefix and boot and ready paths
in a private copy. Missing templates fail preparation.

On Windows 3.1, VMGRID.EXE runs the production continuation pair first.
The two VMs must each report 80x25, 80x50 and 80x25, page 0, heights
16/8/16, both cursor positions, two successful native continuations,
160 callbacks per VM and zero callback errors. The
controller waits for both VMs to retire before starting the two new
editor prompts. Only the last controller requests ExitWindows.

On Windows 95 the two real-mode probes also record both VMD 1607h
queries. The Win32 long-name case runs on the private VFAT volume. The
old NTDOS RMM, IOS, PDB and protected-mode LFN service counters have
no provider on this boot path. The DOS V86 filename probe and guest
Win32 filesystem results are independent.

The 3.1 and 95 profiles exercise two WAV and two MIDI rounds through
the same controller after both prompt windows close. Run these cases
serially with real audio checks. The guest writes ordered MCI records,
the endpoint observer checks both tone frequencies, and both must pass.
Windows 95 also needs its independent startup envelope. Extract SNDBLST2.DRV, VSBD.386, VADLIBD.386, MSADLIB.DRV and MPU401.DRV
from ewin31.zip. Supply the configured installation's MIDIMAP.CFG in assets/setups. Only
the disposable guest copy receives the driver registrations.
