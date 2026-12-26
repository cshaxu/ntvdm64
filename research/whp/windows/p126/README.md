# W9XTIMER and the protected-mode calibration clocks

P126 is a diagnostic variant of P124, using the same guest staging scripts. It samples guest service descriptors on the virtual PIC mask transitions. Checking a DLL registration alone would not establish that a service hook is active or called.

The isolated Win98 SYSTEM.INI lists W9XTIMER.386. This driver and its VDD provide an anchored QPC-derived clock for VTD 00050007h. In the 386 source the hook increments calls on entry. Phase 4 means active. Check the actual slot and the counters together. Older P125 recorded 2,099 calls before the 98 calibration but its first exit from the timer-only mask was inside the interrupt handler. P126 pairs the start with the return to the same routine.

|Guest|Three calls to VMM 0001003Fh|VMM table and slot|VTD table and called slot|VTD 7 original → hooked|Phase, calls before → after, failures|
|---|---|---|---|---|---|
|98|C0375D8A, C0375D92, C0375DA6|C0010C68 + FC = C0010D64|C0052708 + 4 = C005270C|C005293C → C0074472|4, 2003 → 2003, 0|
|Me|C0377FC7, C0377FCF, C0377FE2|C0004858 + FC = C0004954|C0052368 + 4 = C005236C|C00525A0 → C0071D36|4, 1183 → 1183, 0|

On 98 the VMM service calls VTD 00050001h then reads a system time DWORD. Me uses the corresponding VTD slot. No request passed through the 00050007h hook during either measured interval. An earlier #DE trace from 98 shows the resolved indirect call through C0010D64 and the zero divisor. There is no evidence that forcing a nonzero increment in W9XTIMER would help. Preserve the original interface. A change to the guest system clock could affect all applications, rather than just the tight timing loop.

The P126 VMM table inspection is for establishing the route only. Inspection itself consumes time. Use P124 for performance and product observations. The checks are specific to the supplied images. Me also executes the calibration, but the earlier observed #DE was on 98.

Read [the compact observed records](clock.tsv) alongside [the original driver code](../../../../src/addon/win9x-drv/w9xtimer/386/w9xtimer.asm). P126 did not modify that driver, the installation sources or any CPU mirror file.
