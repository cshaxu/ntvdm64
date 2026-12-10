# T495 S5 interactive Setup and FATCMP95 delivery audit

## Scope and ownership

Owner requested review and submission of all pending tracked/untracked product work,
then required APPLY.CMD, SETUP.CMD, WIN.CMD and UNAPPLY.CMD in win101/203/30/31/95-setup
to accept no command-line arguments. The existing internal DRVCFG helper retains its
configuration ABI; it is not a user entrypoint. All twenty entrypoints refuse an
unsupported argument before file operations. Windows 95/98 Setup always uses /IS.
No preparation-only, standalone install or inherited-environment switch remains.

APPLY prompts for host installation media and uses assets/release. SETUP runs the
original first stage, then asks for the host installation directory; Win95/98 also
asks explicitly for its guest Windows directory. SETUP prepares PATCH and registers
VxDs through DRVCFG without executing WIN.CMD. WIN only prompts for launch choices
and launches the installed system. UNAPPLY prompts for the media to restore.
MOUSE.DRV only replaces installation-media content; Win95/98 never copies it into
either PATCH or redirects the installed mouse binding.

The FATADD owner is split into fatcmp95-sys and fatcmp95-dll. Review against HEAD
confirmed the C source differs only in OEM/volume label strings, the assembly only
in device/DLL names and comments, and the native test only in its include path.
BOP58 names FatInit/FatDispatch, request ABI, disk operations and failure semantics
are unchanged. Build targets, publication/retirement, test discovery, environment
requirements and active consumers use FATCMP95. Old names remain only in explicit
legacy cleanup/retirement and historical evidence. See the [split record](fatcmp95-component-split.md).
No thirteen-component host source or original guest source/binary changes occur;
non-error mirror delta is zero points and zero lines.

## Validation

- Complete maintained SPC486 unit checkpoint: 603/603, preparation 13.780s,
  summed build 83.086s, summed execution 81.453s, wall time 136.903s (parallel lanes).
- Twenty entrypoints: 100 invalid-argument refusals; normal Win95 profile always /IS.
- Win101 and Win203 application, setup, launch and recovery; Win30/Win31 setup
  and launch profiles; Win95 handoff, initializer, LFN, launch choices and recovery pass.
- Disabled-VxD fixture passes seven cases using ordinary no-argument launch. It now
  comments disabled profile entries so select mode can retain their identity.
- CAB application/recovery passes with 1968 Win95 and 5584 Win98 members. Replacement
  bytes and original source/restoration hashes match; no PATCH mouse copy is deployed.
- Cached FATCMP95 build and native contracts pass. Both released images match the
  current source/tool receipts and rebuilt bytes exactly, so their existing targeted
  publication is retained without republishing unrelated addons or O:/WINNT.
- Four actual isolated DOS cases pass: ordinary multivolume operations, missing DLL,
  duplicate driver, and missing DLL plus duplicate driver.
- Actual isolated Win95 using the frozen host input from t495-lfn-final/runtime passes
  desktop and FAT mapping/file-sector assertions. Existing exit=1 is explicitly
  accepted, not represented as normal exit=0. The read-only source copy is checked.
- JavaScript syntax, diff whitespace and documentation governance are verified.

The full unit run preceded later tools/test-script-only interface edits; no compiled
source changed afterward. Those edits have the targeted checks above. Script tests
use an owned fake launcher and do not claim original installer execution. Installed
system fixtures use test-owned deployment plus DRVCFG; they no longer invoke removed
public install switches. SourcePackage is the separate real Setup handoff path.

## Retained attempts and limits

An early native contract invocation used the wrong build subdirectory and was
refused by its path guard before writes; the documented fat-check path passed.
An early script fixture exceeded a PIF path field and was moved under the existing
short O:/tmp fixture owner. The disabled-profile test initially lacked the entries
required by select mode; its complete fixture and retained comments now pass.
Earlier automatic-path experiments are superseded and are not acceptance evidence.

This is an addon/tools delivery, not closure of T495 S5. Experimental resident JFT,
DOS7.10 version entries, NLS startup and full fresh Win98 installation qualification
remain outside this commit. No real installation was updated. Local logs remain
under build/t495-local-audit; [machine-readable results](t495-s5-interactive-setup-result.json)
retain the published pair identity, entrypoint hashes and evidence paths/hashes.
