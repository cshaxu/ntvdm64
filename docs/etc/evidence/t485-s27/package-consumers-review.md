# S27 archive / shared-install / tools consumers reconciliation

Read-only checkpoint during parent P15 Full. No O:/WINNT, archive, source, test, shared document or process state changed. No product or test process launched. Existing S27 p2-review.md observation is reproduced against the current files:75 archive entries,66 exact deployed matches,5 different,4 missing. deployment-differences.json freezes hashes and text diffs. This is separate from the currently published product manifest and not a new Full result.

## Five legitimate or attributable overlays

- SYSTEM32/MOUSE.DRV: deployed SHA4d073378df0ca58e9b494081018dfd94f3b300cac8b26bd149019da031a1a6b0 equals assets/release/MOUSE.DRV exactly. addon-manifest.json identifies source src/addon/mouse-drv/mouse.asm. Win101/203/30/31 andWin95 APPLY consume this shared released driver. It is demonstrably an addon overlay, not an unexplained byte alteration. However EXECUTION.md453-459 says addons publish only to assets/release and are NOT part of automatic O:/WINNT synchronization. Exact authorization/origin of this existing local copy is not established here. Preserve the owner install; do not add it to automatic product synchronization or overwrite it merely for archive equality.
- SYSTEM32/VCDEX.DLL: deployed97a1964e... equals current assets/release/VCDEX.DLL. tools/build/worker/units.cmake builds it from current vdd/mscdex/vdd, and package-manifest.c includes VCDEX among product outputs. Invoke-ProductVerification.ps1 checks cache/runtime equality. Archive3679db62... is the preserved original sample DLL; current compiled host provider must overlay it. Do not roll it back to satisfy archive equality.
- SYSTEM32/SETVER.EXE: length11753 equals archive/release; exactly13 bytes differ, offsets653-665. Archive has zero padding there; deployed bytes are entry-length10, WIN100.BIN, version3,30. This is the SETVER data table's Windows1.01 version3.30 entry, not an arbitrary executable-code modification. Current tools/win101-setup/SETUP.CMD expressly configure the same entry on a package-local copy of the released original SETVER. Preserve the current install entry; do not overwrite it with the pristine archive merely for hash equality.
- AUTOEXEC.NT differs only by appended comment and O:/winnt/system32/setver.exe O:/winnt/system32 WIN100.BIN3.30 >NUL.
- CONFIG.NT differs only by appended comment and device=O:/winnt/system32/setver.exe. The two installed customizations match the SETVER table. Current win101 tool generates PATCH-local PIF/config/autoexec rather than editing these global files. Exact origin of these old local additions is not established by this read-only check; their content is coherent owner-install configuration, so do not silently overwrite or move it. No evidence of a product failure from these additions is claimed.

## Four absent archive materials: separate consumer and deployment contracts

All four exact paths are WINNT/SYSTEM32/CTL3DV2.DLL, WINNT/SYSTEM32/LANMAN.DRV, WINNT/SYSTEM32/NETAPI.DLL and WINNT/SYSTEM32/VDMEXTS.DLL. They are absent throughout O:/WINNT, but archive presence alone is NOT proof the current product publication omitted a mandatory file. The current host product manifest enumerates compiled images and none of these four; no current shared-install publisher requiring a full75-member re-extraction was found. EXECUTION.md XP migration rule requires publishing an actually migrated binary to its runtime and testing it; it does not establish that every optional preserved archive input must overwrite every existing owner installation on each host publication.

- CTL3DV2: no packaged NE static importer. Original WOW wkman.c:4694-4701 attempts setting its attributes when present and expressly skips the missing case. An external Win16 application can load it, but no current named application requirement was identified. Classify optional shared-control material absent from this particular installed copy, not a demonstrated startup or Full defect.
- LANMAN.DRV: actual O:/WINNT/SYSTEM.INI selects wfwnet.drv. Original guest wow16/wfwnet/wfwnet.c:682 loads LANMAN_DRV dynamically on network calls; the driver statically imports NETAPI. Thus LANMAN and NETAPI are a real on-demand guest network dependency pair, not anonymous extras. However current unsupported RAP/private transport boundaries are documented in S25 and no specific supported network operation requiring this pair was established here. Record the pair as absent on-demand material, without claiming supported networking broke or that adding DLLs alone enables it.
- VDMEXTS: native debugger extension. No current product/test runtime consumer was found; absent from the current compiled-image publication manifest. Preserve as optional debugger archive material, not a guest startup requirement.

Do not automatically copy these four during the running Full or amend winnt.zip. If the owner chooses an archive-complete install, the existing exact ZIP members can populate only missing paths with manifest hash checks, leaving all five local overlays intact. That is a scoped optional-material deployment, not a mandatory product bug fix based solely on66/75 equality. There is no identified existing all75 shared-install deployment entry to extend. Isolated test archive expansion already includes these inputs and needs no additional extraction.

Separate provenance caveat: archive manifest source paths for CTL3DV2/LANMAN/NETAPI still say src/mvdm/bin86, which predates current src/mvdm-guest split; current exact byte correspondence establishes the live location. VDMEXTS source points at historical src/mvdm-host/vdmexts/obj/i386/vdmexts.dll, absent today; fixed XP source tree has vdmexts source but no matching binary object. The archive itself and manifest agree, but this check cannot promote its historical object path to authenticated XP binary provenance. Preserve that fact for S27's package provenance reconciliation; do not delete the approved binary or fabricate a new source origin. Likewise archive VCDEX records the historical vdd/samples/mscdex path whereas the live compiled provider is vdd/mscdex; distinguish historical archive origin from present product-overlay origin.

## Current tools material sources

Read each APPLY in DIR order: win101-setup,win203-setup,win30-setup,win31-setup,win95-launch. All explicitly resolve ../../assets/release and check their declared released materials. Current preflight counts4,4,8,9,12; all37 references exist (tools-materials.json). Shared script templates come from the tools directory itself. SETVER is copied pristine from release then configured in a selected PATCH/staging directory. Drivers and executable helpers come from release, not another guest installation or historical build output. Current wrappers are tools-owned; publication flows through tools/publish-addons.cmd and generated addon publication, which hashes and atomically publishes addons plus manifest. These observations verify material references/presence only, not installation/uninstallation runtime acceptance.

No tool references were found requiring the four missing shared-install files as patch-package materials. Therefore record these differences by role and actual consumers; do not add them to every Windows Setup patch or change winnt.zip. No mandatory deployment fix is justified by this observation alone. Existing original guest source and binary immutability is preserved.

## Current conclusion and corrections to initial inference

The initial child message calling all four a deployment gap and suggesting copying them was too broad. The final conclusion is5 attributable existing overlays and4 absent optional/on-demand archive members, with no proved current publication omission. Actual per-file role matters;66/75 is an identity census, not9 defects. The package source-path provenance cleanup remains a separate concrete ledger concern. All production files and running Full were left untouched.

## Follow-up: source-field corrections backed by raw Git bytes

Read source-policy.md and existing archive manifest before this local-only follow-up. The fixed old-tree revision is already registered in t485-s1/README.md:199; no new input was downloaded or imported. provenance-recheck.json contains exact hashes and local candidate comparisons.

The following three `files[].source` fields can directly change, without changing archive members or their hash/length fields:

| Archive entry | Correct live source | Bytes | SHA256 |
|---|---|---:|---|
| WINNT/SYSTEM32/CTL3DV2.DLL | src/mvdm-guest/bin86/ctl3dv2.dll | 27200 | 3387135a5075439b9238d6c486b047d4dba8d9a6d1dad6bb74050347c70616db |
| WINNT/SYSTEM32/LANMAN.DRV | src/mvdm-guest/bin86/lanman.drv | 221600 | 60204f58744d38e9201ba958d45c483ce7989b216b98a67ce5aa355af37dec02 |
| WINNT/SYSTEM32/NETAPI.DLL | src/mvdm-guest/bin86/netapi.dll | 108464 | 30a8ed7453779195ad196d2e0a024e05619688c6a101e6b5ae8c6647608bbb1a |

All three live files match the corresponding archive member byte for byte. Their previous src/mvdm/bin86 location is historical ownership, not another binary version.

VDMEXTS origin is now recovered, superseding the earlier unresolved historical-object-path statement. The exact 230912 archive bytes (SHA256 5ad8d07da714e9d9c4391da5fbb75c6e5150c244d570fbbcd89171083b340170) match BOTH:

- this repository revision b5415fe67249246c1c6ab2456d305baf13963d63, path src/mvdm-host/vdmexts/obj/i386/vdmexts.dll, Git blob fa67c6bfd6993c9779a04d35d05250f60f2b0491; removed deliberately by c42616917c4daa98a901b9f801dc56d342ea8492 as a historical host build output;
- already admitted opennt-src-2 revision 5e4619ab61c2aa76151e03973cce340be2933e61, path nt/private/mvdm/vdmexts/obj/i386/vdmexts.dll, read directly through git show as raw bytes.

Therefore its source field can accurately become `opennt-src-2@5e4619ab61c2aa76151e03973cce340be2933e61:nt/private/mvdm/vdmexts/obj/i386/vdmexts.dll (preserved historical NT4/OpenNT build artifact)`. This does not reintroduce deleted host object files or create an external runtime dependency.

The remaining limit is VERSION/BUILD provenance, not byte-source provenance: this historical object has not been proved an XP SP1/SP3 binary or reproducible from the current XP source. Existing SP3 media comparison found no direct I386 match; local opennt-src-2 others/windbg6.6/winxp/vdmexts.dll is a DIFFERENT 116224-byte binary (SHA256 f1f4b2c88a396fd707a1f50c31667227127bc86f731ec4f907fc06bf413fd7b5). No approved substitution was made and no claim that the entire archive is XP is warranted. No runtime consumer requires replacing this optional debugger extension as part of current shared-host publication.

Only this build-owned report and provenance-recheck.json were written. Manifest/source/archive/installed files were not changed; no build, test or running-process operation was performed.
