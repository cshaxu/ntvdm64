# T490 S6 CAB-only import

## Scope and source

Owner requests the completed neighboring CAB utility only. Main baseline is
a61b97077; the independent branch is120ee70a5 with uncommitted generic CAB
changes. inputs.json pins the actual read-only input files. The imported C
body is unchanged. Its source uses the public Windows FDI/FCI Cabinet APIs;
no original guest, Microsoft mirror or installation media is imported.
S5 remains the neighboring Setup-workflow task, not acceptance delivered here.

## Review and bounds

CAB implements list/extract/pack/repack, repeated explicit member replacement,
and continued cabinets. Win95 member names and INF policy are absent. FDI/FCI
own the compression and continuation algorithms. Input is opened read-only;
new output directories are required and failed output remains for inspection.
Name, member count, cabinet count and file-size bounds are explicit. This is
not a recursive archive utility: flat names, ANSI/MAX_PATH and no reserved
Cabinet headers. Existing-CAB reading is limited to128MiB per CAB, even though
packing accepts larger capacities. The README now states this asymmetry rather
than claiming every possible packed output can be read back. Extracted files'
filesystem timestamps/attributes are not restored; repacking retains the
original member metadata.

The neighbor's generic9-cabinet fixture is retained, with added rejection
checks for corrupted CAB input, an existing pack output, nested directories
and a2GiB input. Original input bytes are checked after operations. The large
fixture is explicitly removed by the test after rejection. No Setup runner,
DOSROOT, Launcher change, CABSET compatibility alias or FATADD change is imported.

## Integration and delivery

Canonical tools/build-addon.cmd cab links cabinet.lib through the existing
AMD64 addon producer. The publisher adds CAB.EXE and its source-input hashes;
publication assertions now expect9 utilities and11 drivers. No new build
system, interpreter-based production builder or host component is introduced.
Build, dual publication and targeted results are recorded in result.json.
Owner addon-only rule applies: no host rebuild or Full. Prior Win95 Setup
receipts are not counted as this utility's acceptance.

Main contains unrelated uncommitted Win31 performance documentation. Preserve
those files and their index changes; stage only this task's new index entry.
