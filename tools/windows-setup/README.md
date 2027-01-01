# Windows Setup

Use original Windows 3.0a, 3.1, Chinese 3.2, 95 RTM, 98 or Me media.
Keep a writable copy visible to the guest. Run APPLY.CMD without arguments
and enter the folder containing SETUP.EXE. Keep PATCH and adjacent .BAK
originals with the medium. Run UNAPPLY.CMD with the same folder to restore it.

Boot the chosen DOS directory using run16 VDMBOOT.COM in a dedicated console.
From a shared command prompt use run16 VDMBOOT.PIF followed by the DOS directory.
In DOS, change to the installation directory and run SETUP.EXE. Choose the
destination in Setup and follow its restart prompts. Keep the medium accessible
until installation finishes. No post-installation script is required.

Setup uses the original mouse copy path and reads INSIGNIA.386 and MLTITASK.386
from PATCH. Windows 9x also uses W9XLFN.386 and W9XTIMER.386. Windows 95 selects its own virtual mouse during hardware detection and may
restart Windows while configuring it. Me receives
VMD.VXD. W9XTIMER.DLL belongs in the host SYSTEM32 alongside VDMFAT.DLL.
