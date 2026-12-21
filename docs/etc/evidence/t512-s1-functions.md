# T512 S1 P2 — Function footprint of the released MVDM mirror

Question. How much original host implementation survives compilation and
linking, and how much can the last Large run prove it exercised?

Inputs. [P1 inventory](t512-s1.md) at 638413894, unchanged production sources,
MSVC x86 release worker (SPC486) and WOW32, package t511s6a, manifest
FA31235245A77E552ED17E175B559C61BE854F7FA7D91874338170189156D399.
See the [5,443-row definition ledger](t512-s1-functions.csv) and
[gate evidence](t512-s1-witness.csv). This is a static and archival audit.
No package edits, publication or product reruns.

## Disjoint counts

| Status | Definitions | Physical span | Nonblank | C body output lines |
| --- | ---: | ---: | ---: | ---: |
| both, ordinary COFF and final MAP | 4,130 | 187,669 | 152,244 | 109,711 |
| coff_only, no same-owner MAP function | 1,017 | 25,837 | 20,450 | 15,188 |
| ltcg, final MAP only for /GL | 70 | 1,185 | 1,034 | 883 |
| ltcg_unresolved, no final entry | 11 | 194 | 160 | 131 |
| no_symbol, active without an ordinary COFF function | 14 | 195 | 159 | 127 |
| excluded, inactive C definition candidates | 183 | 9,538 | 8,037 | — |
| build-only, genwowit | 10 | 613 | 468 | — |
| outside, fastwow.asm | 8 | 642 | 470 | — |

The first five rows partition 5,242 active definitions. 5,147 have ordinary
COFF machine-code symbols. Another 70 have linked evidence from the LTCG
unit, giving 5,217 with either kind of evidence. Of these, 4,200 retain
function names at 4,044 distinct image/address pairs. Their source spans
total 188,854 lines, 153,278 nonblank. Alias or folding can share an address.
A missing standalone function does not rule out inlining, another configuration
or another owner. In particular 35 of the 1,017 have a matching object and
decorated name in the older SPC386 worker MAP. Do not attribute the difference
solely to CPU type. Of the 1,017, 25 have no other retained mirror function
in their object, and 992 share an object with a surviving function. Archive
selection and linker elimination are not distinguishable in all cases.

| Image | Ordinary COFF | COFF only | LTCG linked | Final names | Distinct addresses | Linked C output lines |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| ntvdm.exe | 3,602 | 829 | 70 | 2,843 | 2,713 | 69,643 |
| WOW32.DLL | 1,318 | 140 | 0 | 1,178 | 1,164 | 33,215 |
| VDMREDIR.DLL | 166 | 44 | 0 | 122 | 116 | 5,887 |
| NTVDMD.DLL | 30 | 3 | 0 | 27 | 27 | 906 |
| VCDEX.DLL | 26 | 1 | 0 | 25 | 19 | 751 |
| VJOY.DLL | 5 | 0 | 0 | 5 | 5 | 192 |

## Reconciliation procedure

1. Use P1 production translation units and MSVC command flags. Replay /E,
   excluding object, dependency and PDB outputs. Preserve forced includes
   and macros. Extract only nonblank lines attributed to the original C
   file. Run Universal Ctags 6.2 C function tags with start and end fields
   on that stream. Check non-overlap and match 5,238 unique file/name pairs.
   Use the ordered stream for pp_lines because #line numbers can repeat.
   All active C bodies total 126,040 output lines, including 110,594 with
   MAP evidence. The latter excludes the three header functions and one
   assembler procedure. It includes macro expansions and declarations.
2. Scan the original .c files twice, including and excluding #if 0 arms.
   Normalize IFN and IPT forms, join by file and line after #line translation,
   keep renamed compiled spellings in the symbol join. Check missing spans
   in demlfn.c by hand. Exclude alternate signatures of GetPIFConfigFiles
   and StackFree16 and malformed fragments at demlfn.c lines 341 and 392.
   All 183 excluded candidates have no nonblank preprocessing position in
   their span. WOW32 accounts for 147, including 65 in wmmedia2.c.
   Disabled fragments need not compile independently. This is a source
   census of identifiable definitions, with no reconstruction of bodies
   already stripped from this mirror. Header scan found three definitions
   in sharewow.h and wowfax.h. Pair cPublicProc with stdENDP in both ASM files.
3. Read x86 COFF defined function symbols (type 0x20, positive code section,
   external or static), skip auxiliary records, join by image, library/object
   and exact decorated name to public and static f entries in MSVC MAP.
   Check the 323 worker mirror archive members against their object hashes.
   ccpusas4.c is the single /GL intermediate. Remove 84 non-mirror header
   instances (24 linked, 60 object only). All 5,213 remaining C-unit symbols
   match active definitions. Attribute the other four to headers or ASM.
   VA is a preferred image address. The older_386_map field is historical.
4. Start and end refer to the function name through its closing line, including
   internal comments and branches. Count each span once. The original 411,357
   physical lines include 107,652 blank lines. In base/debug alone 16,910
   of 17,206 C lines are blank, including large excluded branch placeholders.
   The P1 file totals therefore overstate the amount of implementation.

## Fourth measure and limits

[T511 S6](t511-s6.md) recorded 705 unit executions and 47 gates. No complete
per-function hit stream survives. Gate assertions and their required paths
support 44 source functions across all six images, with evidence per row.
These are source-path inferences, not sampled PCs or a coverage denominator.
A blank gate_witness means unclassified. The separate [S8 SOL samples](t511-s8.md)
identify WK32ICallProc32MakeCall and InterpretThunk in the same package.
Do not add those samples to the Large run.

The linked body figure is a size indicator only. Globals, types, dispatch
tables, header macros, inlined bodies, generated code, exported ABI and
less common hardware and failure paths matter. No minimum equivalent source
size follows from this audit. For an actual hit count use a separate scoped
coverage build with symbols and child-process collection across the full
matrix, identify test executables separately and keep normal release gates
independent. Running those gates again without collection cannot fill this gap.
