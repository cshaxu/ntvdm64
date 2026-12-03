# Win95 offline patcher retirement and PROMPT diagnosis

Owner request: remove the offline patch executable and every dedicated source,
test and package reference, then investigate the missing `$P$G` prompt.
Owner correction explicitly forbids installer validation of original Windows
kernel files. The main S27 host packet and unrelated work remain untouched.

## Removed responsibilities

The offline utility directory, its identity regression, release executable,
installed O:/WINNT/system32 copy, native build target, manifest row and
APPLY dependency are removed. Cached objects and obsolete shared publisher
scripts are removed too. Historical evidence and unrelated frozen test
packages remain historical inputs, not current source/build/release references.
No replacement validator, decompressor or migration tool is introduced.

APPLY no longer reads or tests VMM32, KRNL386 or RMM, including identity or
existence checks. It configures external addons and SETVER's own private
version table. The VMM32 filename passed to SETVER is a table key, not an
input file. It does not open that Windows file. Existing Windows contents
remain the owner's responsibility.

The old private RMM E79C provider in compat95 had only the retired patched
RMM caller. The current rmmcmp95 VxD owns its independent data view and never
calls that ABI. Remove rmm.inc and route INT2F directly to root_dispatch;
all preceding IOS slots and keyboard entrypoints retain their locations.
Boot-logo E79C/95AB remains in bootlogo.inc. No original guest code changes.

## Prompt cause and correction

The actual O:/WINDOWS/PATCH/AUTOEXEC.NT contained `SET PROMPT=`. WIN.CMD's
compact-environment whitelist omitted PROMPT, so its generated clearing
commands deleted the inherited prompt variable. The original NTVDM
cmdGetInitEnvironment in src/mvdm-host/dos/command/cmdenv.c supplies `$P$G`
when absent, but the launcher's explicit clearing command defeats that setup.
Original COMMAND print_prompt in src/mvdm-guest/dos/v86/cmd/command/tcmd2a.asm
calls print_drive then prints `>` when the variable is absent/empty. That
explains a drive-only prompt instead of the current directory in the screenshot.
This is a launch environment regression, not a PSP/DTA or rendering defect.

WIN.CMD now preserves inherited PROMPT, including custom text; if it is
absent, the generated AUTOEXEC explicitly sets `$P$G`. Host environment is
unchanged. Already running shells need `prompt $P$G` or a fresh launch.

## Verification

Evidence root: build/patch95-retirement. The profile generation regression
uses a custom PROMPT and checks that AUTOEXEC neither deletes nor replaces it.
The installation roundtrip uses deliberately unrecognized byte strings as
VMM32, KRNL386 and RMM, and proves APPLY/repeated APPLY/UNAPPLY leave them
unchanged. This is an installer test, not a boot claim for those dummy files.
Actual runtime uses the owned O:/tmp/p95 original-Windows installation.

The first installer attempt exposed CMD's label lookup failure on the LF-only
APPLY file. Batch files are emitted with CRLF, matching their Git attributes;
the rerun passes. This failure occurred before any installation change.
The native package now publishes ten drivers and eight utilities.

The final runtime and installed-launcher results are recorded in the
[receipt](win95-patcher-retirement.json). Previous VMM restoration receipts
are historical; the current package has no restoration or validation path.

## Follow-up addon/tools audit

Owner requested a complete src/addon and tools check for Win1.x/2.x/3.x/95
kernel patch tools and references. Source, build/publication lists, setup
apply/unapply and installed launch scripts were inspected. The remaining
patch30.exe/patch31.exe names occurred only in the publisher's obsolete-file
delete list; they are removed. COMPAT95's stale statement requiring adapted
VMM32 consumers is corrected to the current external-driver composition.
No active offline kernel writer, NE-header modification, original instruction
patch or named kernel-patcher invocation remains in these two roots.

Win1.01/2.03 use SETVER's own table commands and mouse replacement; Win3.0/3.1
use KRNLEXEC/SFTCON; Win95 uses the external providers. Existing media-file
presence checks in the older setup tools are not binary/version checks or
kernel writes. KRNLEXEC reads structure at EXEC time but does not alter the
image. The VxDs use service registration and owned/data-cache state, not
instruction rewrites. path31/path95 repair configuration/registry paths;
the patches directory name does not make them kernel patch tools.
This is a static source/use audit, not a new all-Windows runtime acceptance.
