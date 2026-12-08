# M0 T492 S9 closure — PE hook and multitasking VxD renames

The owner removed the delivered S9 from the pending sequence. Main commit
52f809f29877a9cac648669ef515f87f70d501a0 contains the implementation,
published addons, setup changes, and regression updates.

## S9 Closure Record

The owner requested early delivery from the main worktree during S8.
The final external names are pehook16.exe and mltitask.386. The former
MULTITSK.386 name is recognized only for upgrade and cleanup. The PE
hook is byte-identical to its prior release. The VxD retains the DDB
device name and guest/host protocol. Its external LE module and linker
export names follow the new artifact. Non-excluded XP mirror delta is
0 points and 0 lines.

The cached addon build and 23-entry release hash check passed. Published
copies also match in O:/W101, O:/W203, O:/W30/PATCH, O:/W31/PATCH and
O:/drivec/WINDOWS/PATCH. The original installed configurations were
backed up under build/t492-s9-installation-f4c67d. The final delivery
receipt is final-delivery.json in that directory.

Win1.01 and Win2.03 Setup and startup-upgrade fixtures passed. Each
isolated Executive launched the actual O:/WINNT/calc.exe and accepted
menu input afterward. Final Win3.0, Win3.1 and Win95 setup profiles,
legacy driver-name replacement, and seven disabled-VxD controls passed.
The three final enhanced-mode guests passed desktop and Alt+Enter
round-trip checks with DOSONLY=0. Win95 uses its existing accepted
exit-code-1 boundary. The earlier Win3.0 plain startup probe timed out;
the maintained fullscreen gate passed on the final artifact.
