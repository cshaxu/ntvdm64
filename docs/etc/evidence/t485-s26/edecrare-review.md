# File61: edecrare.c

XP SP1 blob597a00b2c5edf618a3d00c0f20575ca3757acc9b,
Source/XPSP1/NT/windows/core/ntuser/client/edecrare.c. X07738-X07747
were ten diagnostic markers following already excluded original branches.
None changed selected runtime behavior. No functional difference remains.

Reuse the existing census conditional-arm parser to pair each current error
arm with the original exact guard and closing directive. Restore the original
body height using the existing #error and blank lines. The selected original
bytes are compared before writing; no declarations, functions, branch guards
or executable code outside the ten existing exclusions change. The error
arms remain DBG, disabled, LATER and CUAS_ENABLE variants, not newly invented
conditions.1510 retained nonblank original lines now have their exact original
logical locations. LF and EOF match the original.

Nonerror10points/10lines ->0/0. Raw differences change20points/211lines ->30points/334lines after
restoring excluded-body heights; those raw differences are not claimed as
removed. The file is only-error different, not byte-identical. No remaining
point needs a retention decision. The complete file is source-reviewed;
ten restorations are verified by P26.

Evidence: build/t485-s26/p26/edecrare.original.c, restore-edecrare.py,
edecrare-line-map.json and file61-census. Existing source-linked EDIT native
fixtures were rerun with the final P26 batch; no reuse of P25 tests as
final P26 acceptance.

P26 cached build0, dual26 hashes, native controls42/42 and real SOL Options
passed; see [final receipt](p26-result.json).
