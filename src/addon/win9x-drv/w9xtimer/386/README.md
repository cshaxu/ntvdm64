# W9XTIMER.386

Static Windows 9x VxD. The internal TMRCMP98 device name preserves the diagnostic interface. No original guest or
host PIT instructions are patched. No executable-name matching is performed.

At Sys_Critical_Init the driver joins the V86 INT 1Ah chain only if the
vector points to the SoftPC ROM at F000:FE6E. VTD registers later and sees
requests first. After Device_Init, if the diskette driver has changed this
vector to 001D:FE6E, functions 02h through 05h use the VMM interrupt stack
frame service to enter the original ROM. This leaves the IVT intact. Protected
mode, other functions and other vectors continue down the chain. Initialization
failure and System_Exit remove the hook.

Device_Init registers W9XTIMER.DLL with existing BOP58 through a private ring-0
16-bit code selector. This is necessary because the existing worker dispatch
advances 16-bit IP. The thunk performs no DOS call, nested execution or memory
callback. VTD service 00050007 is anchored to its original value and then returns
host elapsed QPC ticks scaled to the guest's 1193180 Hz unit. IRQ0 and the
host's 55ms scheduling policy are unchanged. Other PIT consumers are not repaired.

The hook saves all registers except its EDX:EAX result, preserves flags and
serializes the synchronous query with guest interrupts disabled. Equal samples
remain legal. On source failure the DLL holds the last value and the driver
increments a failure counter; it never changes clock source or invents ticks.

Failed initialization releases the VDD registration and selector before returning
carry. System_Exit unhooks the service before releasing those resources. If
unlinking fails they remain valid until worker exit. Dynamic unloading is not
supported. Each worker owns its own DLL state. The VMM and host worker retain
ownership of their existing service and module lifetime mechanisms.

DeviceIoControl code 1 returns six DWORDs: signature TMR8, initialization phase
(4 means active), call count, failure count, and initial host sample low/high.
Open/close control calls succeed; unknown codes and missing/short buffers return
ERROR_INVALID_PARAMETER. This is observation, not a guest clock control API.

Build through tools/build-addon.cmd w9xtimer and w9xtimer-vdd. Source-level
external-boundary tests execute the assembled initialization and hook with the
existing Unicorn fixture; real 16-bit selector/BOP transition requires guest
integration evidence. Install using tools/windows-setup, from assets/release.

The hook-chain header follows the documented Hook_Proc convention:
https://jacobfilipp.com/DrDobbs/articles/DDJ/1996/9605/9605c/9605c.htm
