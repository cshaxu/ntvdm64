# T485 S27 P21: performance handoff integration review

Status: cached build and dual publication passed; 13 lifecycle cases, three visual flows and Full33/33 passed. See [final receipt](p21-result.json). This delivery does not close S27.

## Scope and baseline

Main base: `277ca306aac1dc7091b03bfd2e56ee1ee14e8161` (P20).
Applied performance handoff: `787d4c175dce83b6464d6dbc1d0aac0e8f585f06`.
The handoff's older performance measurements remain tied to their recorded
binaries; they are not relabeled as new merged-package speedups.

The actual staged product/build change comprises23 source files and5 build
files. No files under mvdm-host, non-mvdm or mvdm-guest changed. Mirror delta
against P20 is zero:1407 non-guest mirror files,871 byte-identical,1178 identical
after evidenced original #error exclusion,229 different,1731 points/32914 lines.
These are mirror metrics, not added/deleted autonomous-source line counts.
S27 audit progress remains162/237 files, covering1277/1809 initial diff points;
75 files remain for ordered delivery. Cumulative actual reduction is78 points
and182 lines. This interposed performance repair
does not consume new mirror audit positions or close their pending decisions.

Integration preserves both bodies of work: mainline's XP original-layout/client
headers, probe binding and procedure-map object survive; the performance
native-frame include/unit and provider/export additions are applied. The two
Git conflicts were docs/etc/README.md (retain both evidence indexes) and
tools/build/wow32/units.cmake (retain the mainline original procedure-map unit
and the performance native-frame unit). Root resolved both; precomp.h and
link-order.cmake merged automatically. The
read-only comparison separately finds three src/build files differ from handoff
bytes: control-client/precomp.h, link-order.cmake and units.cmake. All other25
src/build files match handoff exactly. A whole comparison between unrelated
branch tips would incorrectly include the mainline migration and is not used
as the P21 scope. See build/t485-s27/p21/integration-source-identities.json and
build/t485-s27/p21-provider-readonly/result.json.

## Actual providers and lifetime review

- The typed WINAPI name_equal provider occupies the matching table slot; the
  DLL implementation reads the already-declared C WND layout with byte lengths.
  B does not copy that layout. Binding validation includes the provider.
- Page-domain graph-field and observation-update interfaces retain cdecl;
  ordinals311/312 append without replacing prior exports. Private worker exports,
  implementations and declarations are connected by the final build.
- The stdcall native AdjustWindowRectEx wrapper is selected only for dlgbegin;
  it includes windows.h alone, avoiding recursive local macro redirection.
- PolyPatBlt translates20-byte producer records to24-byte WOW64 native records,
  preserving handle sign extension versus color zero extension, bounded
  allocation and native LastError. Native operation/mode remain unchanged.
- Scoped name readers are acquired only after successful binding/generation
  retention and dropped before final binding release. Old text survives until
  the last reader leaves. Graph scratch is invalidated before owning pins leave.
- Field commits resolve every requested exact generation before writes. Partial
  relation validation checks full identities and cycles, preserving omitted
  observations. No callback occurs under the prepared local publication commit.
- Native menu retirement retains pending debt through suspended outer scopes;
  actual dead targets permit retirement, and failed creation supplies its exact
  HWND. This does not treat nested callback return as final destruction.

No concrete new product defect was identified in this bounded read-only review.
It is not exhaustive proof or a substitute for the running Full. Research-named
helpers/counters remain in the imported code; no broader cleanup is claimed.

## Verification achieved and failures retained

Cached full product build exit0 and dual publication exit0 are recorded under
build/t485-s27/p21. publication.json contains26 matching location entries for13
components. This is the merged package, not the old handoff runtime.

The first fixture link failed in two lifecycle variants because user32.lib's
_IsWindowUnicode@4 conflicted with the original winmgrc.c provider. The fixture
link boundary was corrected; this was not accepted as a product source failure
or a reason to alter the mirror. The retry build and lifecycle retry exit0 are
retained alongside the failed logs. performance-inputs/runs.json records13
lifecycle cases, all exit0 without timeout. A desktop access-denied/error5
attempt was retried in the usable desktop environment; its failed evidence is
retained, not converted into a passing run.

Three actual visual flows exited0 and were inspected: SOL Options13 controls,
Custom8 controls, Best Scores12 controls. Their inspected frames cover complete
controls and painting, not merely process/window existence. Earlier diagnostic
or handoff images are not substituted for this merged-package verification.

Full consolidated33/33 passed:10 original passes,22 previously unexecuted gates,
plus the successful Win95 MIDI targeted retry. The original MIDI endpoint
assertion failure remains recorded; native control and retry passed without
product changes or relaxed thresholds, so no root-cause repair is claimed.
The first retry failed package preparation before guest startup. Windows95
retains its accepted exit1 boundary. Other-session audio-test changes and
the screenshot remain outside this delivery.
