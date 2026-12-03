# m0-t220 historical record

Consolidated task record. Raw contemporaneous records are retained in the external documentation archive.

## m0-t220-closure-20260815.md

# M0 T220 Closure: DEM process-resource ownership

## Scope and result

T220 audited the process-resource contract that lies between the guest DOS
`$Exec` path and current direct DEM host tokens. It did not implement a
process-lifecycle BOP workaround. The accepted result is a bounded direct
namespace owner transaction plus two explicit rejections: no pre-`DOS_ABORT`
cleanup at `50:3C`, and no adapter-owned JFT/SFT reconstruction.

## Requirement-to-evidence audit

| T220 requirement | Evidence | Result |
| --- | --- | --- |
| Identify the true process identity rather than treating `50:36 DX` as an owner. | [S1 map](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t220-s1-dem-process-resource-ownership-map-001.md.txt), [S2 design](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t220-s2-bounded-dem-process-read-design-001.md.txt) | `CurrentPDB` is the sole admitted identity input. |
| Preserve bounded guest access. | [S3 helper result](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t220-s3-dem-current-pdb-helper-result-001.md.txt) | Exact two-byte registered read only; no PSP/JFT/SFT walk. |
| Associate direct Open/Create/CreateNew tokens with that identity. | [S4 transaction map](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t220-s4-direct-dem-resource-transaction-map-001.md.txt), [S5 result](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t220-s5-direct-dem-namespace-owner-result-001.md.txt) | `50:03/12/22` snapshot PDB before direct host open; owner-zero is refused. |
| Verify the new source seam in the actual modern link graph. | S5 source-only closure result | 138 current composition sources plus source-built CPU5 core/mantle link under MSVC x64 `/MT`; no S74 artifact, `bochs.exe`, or native guest execution. |
| Preserve original PDB-termination ordering. | [S6 admission map](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t220-s6-dem-pdb-termination-admission-map-001.md.txt) | `50:3C` remains a guarded pre-`DOS_ABORT` notification; it does not release direct host tokens. |
| Decide JFT/SFT ownership. | [S7 representation map](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t220-s7-direct-token-jft-sft-representation-map-001.md.txt) | Guest DOS retains JFT/SFT publication and `$close`; adapter tokens remain a private `AX:BP` host-handle-field substitute. |

## Accepted deliveries

- `c77c9858`, `ffdd4550`, `4eb624f6`, and `5dfa71c2`: ownership source map,
  bounded identity design/helper, and transaction map.
- `6840822c`: owner-bearing direct token transaction and focused regressions.
- `2be717c6`: source-only full composition closure recipe and strict compiler
  correction.
- `5026e37b`: pre-abort lifecycle-binding rejection and S7 admission.

## Verification

- Focused MSVC x64 `/MT` file-session and local-file owner fixtures pass.
- The fresh source-only composition audit DLL links with exit code zero after
  rebuilding the full CPU5/Pentium-MMX core/mantle seed and 138 current
  composition sources.
- Documentation governance verification and `git diff --check` pass at the
  closure delivery.

## Retained limitations and transfer

T220 does not close DEM as a whole, FCB/search/VDD/device ownership, normal
parent return, COMMAND execution, or any BOP-family runtime. Its direct-token
owner field is not a license to use `50:3C` as a global teardown.

The successor **M0 T221** is admitted from this transfer as DEM host namespace
and handle owner-package recovery. Its first S produces the complete package
owner/ABI/failure ledger and shared-profile disposition before any provider
work; trace remains integration evidence only.

