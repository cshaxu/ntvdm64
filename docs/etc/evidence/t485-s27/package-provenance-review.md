# S27 eleven unresolved archive-source labels

Read-only investigation. No archive, guest, installed file, source, manifest
or shared governance changes. S27 admission correctly distinguished archive
hash consistency from provenance. This report is evidence for that active
scope, not a new status ledger.

The source policy permits original XP replacement and owner-approved media
use; original guest modification/rebuild remains forbidden. Existing package
approval does not make every retained member an original XP file.

## Fresh independent verification

Current archive and eleven member hashes were checked, not assumed from the
manifest. The approved Professional ISO was read as ISO9660 without mounting
or changing it. Its SHA256 is
FD8C8D42C1581E8767217FE800BFC0D5649C0AD20D754C927D6C763E446D1927,
matching the previously approved input in t485-s1/README.md. Ten selected I386
members were read from their directory extents and expanded using Windows
expand.exe into this evidence directory only. Their hashes agree with the
existing sp3-professional-media.csv. AUTOEXEC.NTT/CONFIG.NTT filenames here
are local evidence output names, not installed names.

Exact identities are in provenance-results.json. The original NT4 witnesses
were independently read at O:/repos.external/opennt-src-2/binaries/nt;
the repository HEAD is recorded, and both matching NT4 config witnesses also
exist byte-identically under nt/private/mvdm/bin86.

## Conclusions and actual consumers

| Archive member | Actual origin | Consumer / disposition |
| --- | --- | --- |
| SYSTEM32/COMM.DRV | Approved XP SP3 I386/COMM.DR_, freshly expanded byte-identical | Original WOW kernel ldboot.asm names COMM.DRV. Correct stale source label; no replacement needed. |
| SYSTEM32/MOUSE.DRV | Approved XP SP3 I386/MOUSE.DR_, freshly expanded byte-identical | Original WOW kernel ldboot.asm names MOUSE.DRV. This is the 2032-byte original, not addon MOUSE.DRV in release. Correct label only. |
| SYSTEM32/FASTOPEN.EXE | Approved XP SP3 I386/FASTOPEN.EX_, freshly expanded byte-identical | User-invoked original DOS utility; retained original guest source fastopen.asm. No mandatory startup use found. Correct label only. |
| SYSTEM32/GRAPHICS.COM | Approved XP SP3 I386/GRAPHICS.CO_, freshly expanded byte-identical | User-invoked original graphics-print utility. G009 records existing archive/runtime pairing. Correct label only. |
| SYSTEM32/GRAPHICS.PRO | Approved XP SP3 I386/GRAPHICS.PR_, freshly expanded byte-identical | Original graphics/grload.asm explicitly opens GRAPHICS.PRO. Correct label only. |
| SYSTEM32/LOADFIX.COM | Approved XP SP3 I386/LOADFIX.CO_, freshly expanded byte-identical | User-invoked DOS placement utility; G011 records original binary/source pairing. Correct label only. |
| SYSTEM32/autoexec.nt | Exact OpenNT-src-2 original binaries/nt and bin86 AUTOEXEC | Default DOS startup script loads mscdexnt, redir and dosx. It is not XP SP3 AUTOEXEC; see semantic differences below. |
| SYSTEM32/config.nt | Exact OpenNT-src-2 original binaries/nt and bin86 CONFIG | Default DOS startup configuration used unless PIF overrides. It is not XP SP3 CONFIG. |
| SYSTEM32/EGA.CPI | Exact OpenNT-src-2 binaries/nt/ega.cpi, 117433 bytes | Historical nt_fulsc LoadCPIFont import explained by T422. Current code has no such active reader; see updated consumer audit below. It differs from XP SP3 EGA.CPI. |
| SYSTEM.INI | Same base bytes as XP SP3 SYSTEM.IN_ and OpenNT-src-2 system.ini, plus preserved project WFWNET boot section | WOW profile consumer; T423 S3 explicitly preserves live [boot] network.drv=wfwnet.drv. Register derivation, do not call the full file byte-original XP. |
| SYSTEM32/dumpbin.exe | Exact installed VS2022 MSVC14.43.34808 bin/Hostx86/x86/dumpbin.exe; embedded version14.43.34809.0 | Modern linker stub, not XP or guest. No package-specific production/build consumer found; generic developer dumpbin invocations use compiler environment. Requires package-scope disposition. |

Thus six obsolete labels can be closed directly as original XP. Two configs
and EGA have exact old-original provenance but still require XP migration
disposition. SYSTEM.INI has identified base and project configuration
derivation. dumpbin has exact modern-tool origin; this does not by itself
justify its place in the runtime guest archive.

## Genuine remaining migration differences

Comparisons retain original bytes. A secondary text comparison removes CR
only to explain content; it is not an identity test.

- AUTOEXEC: current NT4 original ends after loading DOSX. XP contains its
  original Sound Blaster commentary and `SET BLASTER=A220 I5 D1 P330 T3`.
  Therefore it is not merely a newline issue. New audio defaults must not be
  silently declared equivalent to the current package.
- CONFIG: current comments say Windows NT and use tabs; XP wording differs.
  More importantly current `files=20` differs from XP `files=40`.
- EGA: current SHA30f80947... is an independently identified older CPI file;
  XP SHA4317c053... differs. No unsupported assumption that their font content
  is equivalent is made. Existing T422 import record explains how the older
  source entered the package, not why it must remain after XP migration.
- SYSTEM.INI: only normalized content difference from XP is the appended
  `[boot] network.drv=wfwnet.drv` selection. That existing configured profile
  is explicitly preserved in T423 S3 evidence. It is configuration, not an
  edited executable; retain derivation transparency separately.
- DUMPBIN: byte hash D9217BB9... exactly matches the installed Hostx86 tool,
  not the different Hostx64 binary. Its strings identify a linker stub that
  invokes LINK.EXE; simply retaining this one executable does not establish
  a working self-contained developer tool. Earlier control-source audit also
  recorded the package stub could not disassemble. No claim is made about
  distribution licensing or new approval: that requires explicit package
  policy/owner disposition, rather than treating baseline preservation as XP.

## Recommended parent action

Correct six stale labels with the concrete ISO/member identities. For the
three old-original inputs, apply standing XP-original replacement approval
only in a coordinated product batch with affected configuration/font/audio
checks; do not change them during the running Full. Preserve SYSTEM.INI's
explicit configured WFWNET choice unless the product owner chooses otherwise,
and record exact derivation. Determine whether dumpbin should leave the
runtime archive; this child is read-only and has not removed it.

References: t485-s1/README.md media section; sp3-professional-media.csv;
g009.md and g009-result.json; g011-g013-source-review.md and final delivery;
m0-t422-s2-user-client-lifecycle-ledger.md E18; m0-t423-s3-hidden-console-ledger.md
live SYSTEM.INI preservation; source-policy standing original replacement.
No fresh guest execution or publication acceptance is claimed by this report.

## Follow-up: complete replacement consumer audit

Read-only follow-up while P15 Full runs. No build or test was started.

### AUTOEXEC.NT

Both old and XP scripts retain identical effective `@echo off`, load-high
MSCDEXNT, redirector-before-DOSX ordering, and `%SystemRoot%\system32` paths.
Neither contains a custom PROMPT, COMSPEC, host installation path, PIF flag,
or addon required by this project's modern-host integration. The sole new
effective XP instruction is `SET BLASTER=A220 I5 D1 P330 T3`.

cmdconf.c preprocesses SET/PROMPT/PATH separately into environment entries;
cmdenv.c supplies default PROMPT and substitutes the guest COMMAND COMSPEC.
Their package-aware provider logic is independent of the default script.
Replacing the script therefore does not remove those host bindings.
cmdmisc.c's first-command path consumes the initialized BLASTER and calls
nt_sb.c::SbReinitialize, which parses A/D/I/P and configures the selected
device. WOW explicitly bypasses that DOS SB path. The new variable can
override an inherited BLASTER value according to the original startup rules;
that is a real XP default behavior change and must be tested, not described
as comment-only. It is not a reason to retain the NT4 script without evidence.

Recommendation: replace the whole member with verified original SP3 bytes,
do not merge or reformat it. Preserve user-selected PIF AUTOEXEC overrides.

### CONFIG.NT

The only changed effective instruction is FILES=20 -> FILES=40. DOS=HIGH,UMB
and HIMEM's `%SystemRoot%\system32` path remain identical. There is no
COMSPEC, PROMPT, DOSONLY, shell override, addon path or modern host adapter
line in the old default requiring preservation. FILES is the original guest
DOS configuration contract; no host special dependency on literal20 was
found. The XP file increases the default table capacity, not a different
execution path. The larger guest table can consume modest extra conventional
memory; memory/COMMAND validation should use the final package.

Recommendation: use original SP3 member exactly. Do not carry forward the
NT4 comment wording or FILES=20 merely because existing tests used them.

### EGA.CPI: correction of historical-consumer assumption

Fresh search across selected src (C/H/ASM/INC), tools and tests finds no
active EGA.CPI or LoadCPIFont reference. The remaining LoadCPIFont name is in
the historical obj.vdm/daytona/ntvdm.prf, not executable source. Thus T422's
earlier import/use record establishes origin, but no longer establishes a
current font reader. Current load_font paths use original ROM/application
font sources. This corrects the initial report's present-tense description.

The file remains an original DOS code-page/font resource available to guest
programs. No project-private configuration or host pointer/ABI is encoded in
it. Replace with the identity-verified SP3 member under standing original-file
approval; retain no invented compatibility branch or copied font parser.
Current console-font-restore tests exercise host restoration, not EGA.CPI
loading, and must not be described as proving consumption of this file.

### Stage, installer and acceptance scope

`tools/build/native/stage-system32.cmd.in` copies the baseline package tree
before overlaying product images; `stage-runtime.cmd.in` derives isolated
stages. Neither rewrites these three default media inputs. Archive member
verification must therefore compare the archive, assembled release package
and actual installed package identities after replacement. Hash parity is
appropriate delivery evidence here, but not a replacement for runtime checks.

Win30/Win31/Win95 launchers generate their own PATCH CONFIG/AUTOEXEC and bind
them explicitly in PIF. For example Win30 uses FILES=128 plus KRNLEXEC/SFTCON
and its own PATH/TEMP; it does not copy this default FILES value. Existing
win31_setup_profile_generation_test.ps1 and
win95_launch_profile_generation_test.ps1 assert these PIF/config relationships.
Their passed results do not cover the new default AUTOEXEC BLASTER value.

Minimum relevant validation after coordinated publication:

1. Archive/source identity and staging/installed hash checks for exactly
   these three members; retain all other archive entries unchanged.
2. Existing real COMMAND exit/default startup gate on the final package,
   with a bounded invocation of SET BLASTER, SET COMSPEC and SET PROMPT to
   observe new default BLASTER and preserved host-derived guest COMMAND/prompt.
   Reuse existing environment observation machinery; no new test framework.
3. Existing default-config DOS device/media gate and original MEM check,
   covering HIMEM/UMB startup plus a bounded open-handle check if FILES40
   capacity is to be claimed explicitly. Device smoke alone proves neither
   exact SFT capacity nor a specific free-memory total.
4. Existing DOS audio case (`verify-win16-shell-hook-probe.ps1 -Case dosaudio`)
   on the final default package. Its successful DMA output is relevant to
   BLASTER; WOW media need not be rerun solely for this DOS environment change.
5. Existing profile-generation tests or unchanged-input evidence that PIF
   overrides still select generated configs. Do not rerun every desktop solely
   because an unused CPI file changed. No existing test establishes CPI-file
   code-page rendering; record that limit instead of claiming a font pass.

These are targeted suggestions, not tests performed or a request to restart
the in-flight Full. A later S closure follows the parent's governing gate.

### dumpbin active-use search

Searched current tools, test, src and build controls for dumpbin references.
No active script explicitly resolves `%PackageRoot%\system32\dumpbin.exe`,
O:/WINNT/System32/dumpbin.exe or the archive member. Actual references are:
compiler-wrapper `dumpbin.exe /symbols`, caller-supplied Dumpbin parameters,
and Get-Command/PATH-resolved developer tools. One Python checker accepts
dumpbin text output, not an executable. None requires the archive copy.
Generic PATH may of course be configured by a user to find any executable;
that is not a repository dependency. Removing this package member would not
remove the MSVC tool used by builds or symbol tests. No removal is performed
by this read-only agent.
