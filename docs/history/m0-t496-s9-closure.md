# M0 T496 S9 closure

S9 closes the mouse and display scope. T496 remains open. No changes to
host, original guest binaries or XP mirrors. The next item is the
[GRPCONV drive query review](../proposals/proposal-win95-setup-installation-001.md).

- [P1](../etc/evidence/t496-s9-p1.md), 8460a1193, routed the standard mouse
  through *vmd at Setup handoff. The early Me hardware dialog moved and
  the installed 95, 98 and Me desktops responded to mouse clicks.
- [P2](../etc/evidence/t496-s9-p2.md), f60f9b88f, installed the missing VGA
  model for the detected Video Seven device. The existing 95 and 98
  display files remained byte identical.
- [P3](../etc/evidence/t496-s9-p3.md), 49dc8965e, kept the DOS 8 loader's
  extended memory entry while preserving the Win95 Full audio fix. The
  published addon passed machine, DOS, Win95 desktop audio and fullscreen,
  and Win98 mouse checks. No whole Full rerun.

## Cold boot witness

Local build/t496-s8/p1 contains the following isolated observations.
Frozen host 97A3C991-2A70-4FD9-9B18-3622C4DD493D ran the P2 retained
installation from s9disp2, with COMPAT95 updated in the private copy.
s9xms verified the other twenty payloads, continued past the memory
error, completed PostRunOnce and exited 255. This value alone does not
establish a requested reset. The next launch used the same SYSTEM.DAT
(5ACC2A8BDD116C0BEB07BB65B39AE53CE6520647E9083F370C61D1483089E61E).

The short s9desk observation expired during device setup. Its disk was
discarded as an input. s9fullboot restarted from s9xms. It reached the
login dialog without a display warning. The guest reported DLIMPORT not
responding after login. Ending it manually produced error 0D. The return
to the gray background and the subsequent observation timeout do not
constitute a successful login. See tasks.png, dlimport.png and after-end.png.
With the same disk on the earlier 6570F80E host, s9control also remained
busy before Explorer appeared. Requesting the task list produced a busy
warning. This does not isolate the cause to a host revision or DLIMPORT.

s9recover started from s9fullboot's retained disk without registry or
driver repair. Explorer appeared, the mouse opened Start, and Shut Down
reached the safe power-off screen. Only this powered-off disk was used
for s9fresh. SYSTEM.DAT matched before and after copying
(A9B37093DAC8BC765769B51B070CAB91727F083BB605C8D9249060B78DC0148C).
The cold guest responded to mouse movement, a click on Cancel at login,
and a click on Start. No display prompt or manual display repair occurred.
Shutdown reached safe power-off again. Both runs retain desktop.png,
start-menu.png and poweroff.png. A powered-off guest awaiting the test
deadline is not a normal worker exit.

The Me INF remained CFCCDAD456824297C111A784734440AAD81ABF43ED30D8649E3386108BC5EF73
from s9xms through s9fresh. The boot driver remained pnpdrvr.drv, the
description VideoSeven(VGA), and the enhanced mode mouse *vmd.

The owner kept manual restart. S10 owns the disk warning answered during
GRPCONV. S11 must investigate first-login progress and DLIMPORT without
manual task termination, including the error on that intervention.
S13 retains fresh three-media acceptance. Neither recovery nor the cold
desktop proves an uninterrupted installation.
