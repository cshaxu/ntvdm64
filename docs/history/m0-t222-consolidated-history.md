# m0-t222 historical record

Consolidated task record. Raw contemporaneous records are retained in the external documentation archive.

## m0-t222-closure-20260816.md

# M0 T222 Closure: DEM Direct/Readonly drive-view provider

## Scope and result

T222 recovered one shared `dem_drive_view_provider_v1` for the selected DEM
drive-view owner family in Direct and Readonly profiles.  The completed work
set is `50:0D/0E/0F/10/13/14/15/18/19/1A/1B/1C/25/41/46`: selected drive,
volume/media state, CWD/default drive, clock, DTA, DPB/full-DPB/list, and
computer identity.  All guest memory transport remains fixed-width checked
mechanical actions; no BOP semantics enter Bochs or mantle.

## Requirement-to-evidence audit

| Requirement | Evidence | Result |
| --- | --- | --- |
| Original owner/ABI/failure analysis | [S1 ledger](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t222-s1-dem-drive-view-source-abi-failure-ledger-001.md.txt), [S1 design](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t222-s1-drive-view-provider-design-001.md.txt) | All 15 identities map to their OpenNT DEM source owner and an explicit Direct/Readonly disposition. |
| One provider-owned state boundary | [P1 migration](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t222-s2-drive-view-state-owner-migration-001.md.txt), [P2 route migration](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t222-s2-drive-view-observation-route-migration-001.md.txt) | Copied profile, drive/volume snapshot, CWD, boot/default drive and DTA state are owned by the selector-blind bx-vdm provider. |
| Checked guest output and source layouts | [DTA P6](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t222-s2-drive-view-dta-provider-migration-001.md.txt), [media P11](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t222-s2-drive-view-media-id-session-regression-001.md.txt), [DPB P13](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t222-s2-drive-view-dpb-session-regression-001.md.txt) | Output uses typed checked actions; excluded drive and no-write failure terminals are covered. |
| Clock capability disposition | [clock P12](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t222-s2-drive-view-clock-session-regression-001.md.txt) | Queries are host observation in both profiles; absent an explicit clock capability, setters preserve AL-only non-mutating failure. |
| Host-integrated identity | [identity P14](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t222-s2-drive-view-computer-name-session-regression-001.md.txt) | A minimal `GetComputerNameW` to OEM shim preserves the original 16-byte/CX=01FF contract and retains its failure branch. |
| Full selected-package regression | final `032` attempt is recorded as scratch contention; fresh `033` run below | All 15 identities run through normal package session under both Direct and Readonly with exit zero. |

## Verification

The final fresh fixture used MSVC x64 `/MT` and completed with exit `0`:

```powershell
powershell.exe -ExecutionPolicy Bypass -File tools/probe/Invoke-T198S16BootNamespaceVdmX64Probe.ps1 `
  -RepositoryRoot O:\repos.hobby\ntdos64 `
  -BuildRoot O:\repos.hobby\ntdos64\build\M0-T222-S2\033-drive-view-full-family `
  -Fixture dem-drive-view-session -HostArchitecture x64
```

The standard probe left only its compile recipe in this environment, so the
same generated source closure was compiled with `compile.cmd`, linked with its
MSVC x64 response closure, and the resulting fixture exited `0`.  The
disposable scratch root was removed after this record.  Documentation
governance verification and `git diff --check` pass for the closure delivery.

## Retained limitations and transfer

T222 does not admit raw-media/DASD, file/handle/FCB/search reopening,
Redirector, COMMAND, XMS, DPMI, WOW, Bochs/mantle changes or a native trace.
Overlay and Virtual interfaces remain retained but receive no new behavior.
The next numeric task must be selected and admitted from the Queue with its
own owner-package source/ABI/failure map; T222 does not reserve that task
number or claim broader BOP closure.

