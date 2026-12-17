# T500 host dependency decisions

## S1 inventory

[Opening identities](t500-s1-admission.json) and [inventory](t500-inventory.json)
use the same product tree. Compared 81a1caee4 to ff8fe1499 outside docs
and release assets. No build, source, fixture or test change since the
[covered Full](t499-closure-results.json). Reuse it for S1 through S5.
Only S6 may integrate code. Build and run Full again at final delivery.

Of 4152 tracked src paths, 111 addon and 1746 guest paths are producer
populations. Of the remaining 2295, 1871 appear as absolute src inputs in
Ninja commands or as MSVC includes of selected objects, 121 are additional
template, assembler, include, resource or export inputs, 245 other data
and support paths, 58 C or header paths without direct edges (listed).
The latter include Linux backends, library alternatives, generators and
reference headers. Absence is not evidence of dead code. No removal based
on that list. Checked 214 build/selector paths (CMake lists, cmake and
cmake.in, tools/build and tools/build.cmd). Product selection follows the
worker units, generated CMD and Ninja dependency closure, including
prerequisite EXEs of DLLs. Target tuple gives distinct absolute source
paths, object switches, matched source headers and objects without matched
source headers. Includes can be absent for generated or system-only units.
Counts overlap across targets. No missing product target. Commands and
includes do not prove linked reachability or inactive preprocessor arms.
No exhaustive disassembly of indirect guest calls or third-party payloads.

Parsed named PE exports with their ordinal tables for all 13 images. The
inventory records counts and SHA256 of sorted compact JSON name-to-ordinal
maps. Crossed worker lookups in both addon DLLs with strings in their
released binaries and actual exported ordinals. Scanned released 386 files
for immediate EAX signature, ECX operation and C4 C4 B1. Cross-checked
assembly macros, comments, binding slots and test-only observer dispatch.

| Trigger and owner | Host dependency and XP control | Risk and check |
| --- | --- | --- |
| COMMAND service byte and MLTITASK callback | MS_bop_4 precedes XP CmdDispatch | Lost current VM on native execution. Compare registered, absent and DOS paths in S2. |
| VMM client and INSIGNIA | B1 signature selects Compat over original virtual_device_trap | Queue and callback lifetime, investigate missing 16 in S3. |
| W9XLFN initialization | DEM bindings plus VDD registers, handles and filesystem projection | Missing exports prevent attachment. Check PSP and conversion in S4. |
| W9XFAT initialization | VDD state and mapped CreateFile, FindFirst, drive mask and type | Host drive leakage if bypassed. Check matching projection in S4. |
| SP3 REDIR installation | XP interrupt operand in vdmredir.h | A completed pipe can lose its guest callback. Check vector and completion in S5. |
| WOW startup and legacy INSIGNIA | Guest environment and original NIDDB | False positives. Check default dispatch and paths in S3 and S5. |

The name sweep included historic and current driver names, OS labels,
guest SYS/EXE names, VDD lookups, BOP constants, environment projections,
version and selector inputs. No extra version-specific host switch
established by those leads. Unknown external consumers are outside the
released set. Keep published interfaces stable.
