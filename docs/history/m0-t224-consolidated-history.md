# m0-t224 historical record

Consolidated task record. Raw contemporaneous records are retained in the external documentation archive.

## m0-t224-closure-20260817.md

# M0 T224 Closure: COMMAND Standard Handles And Child Redirection

## Scope And Result

T224 recovered the selected COMMAND standard-handle and non-pipe child
redirection owner package: `54:06/08/0A/0B`, with its required profile and
completion lifecycle. It does not close COMMAND as a whole, historical pipe
workers, DEM pipe/SFT continuation, a native trace, or guest multi-program
DOS `EXEC`.

## Requirement-To-Evidence Audit

| Requirement | Evidence | Result |
| --- | --- | --- |
| Whole owner/source/ABI/failure map | [S1 map](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t224-s1-standard-handle-redirection-source-abi-failure-map-001.md.txt) | COMMAND and DEM identities, original source owners and exclusions were mapped before implementation. |
| Opaque stream contract | [S2 record](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t224-s2-command-stream-session-provider-001.md.txt) | `54:06` publishes generation-scoped tokens only after Direct CLI admission; no host handle enters guest ABI. |
| DEM pipe limitation | [S3 audit](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t224-s3-dem-pipe-sft-state-abi-failure-map-001.md.txt) | `50:47/48` retain explicit no-pipe failure in every current profile. |
| Shared COMMAND child lifecycle | [S4 map](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t224-s4-command-child-redirection-source-abi-failure-map-001.md.txt), [S5 record](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t224-s5-command-shared-child-redirection-provider-admission-001.md.txt) | `54:08/0A/0B` are one typed private provider, not independent endpoint patches. |
| Profile and package regression | S5 P3 record | Direct gathers the checked `54:08` ABI and consumes one completion; Readonly, Overlay and Virtual refuse before host-child dispatch. |

## Verification

The focused `command-child-redirection-package` fixture compiled, linked and
ran under MSVC x64 `/MT` in disposable
`build/M0-T224-S5/012-package-route-profiles/` with `linkExitCode: 0`,
`runExitCode: 0`, and `passed: true`. It covers Direct `54:06` token creation,
Direct `54:08` packed stream/tail/environment gathering, Direct `54:0A`, and
one `54:0B` completion consumption. It proves the other three profile modes
cannot fall through to the Direct backend. Documentation governance and
`git diff --check` are run for this closure delivery.

## Retained Limitations And Transfer

The historical `cmdexec.c` broker/event-thread and `cmdredir.c` pipe worker
composition cannot directly link into the MSVC x64 CLI process because of its
CCPU/SAS, 32-bit pointer, SoftPC and legacy-thread dependencies. The retained
source-derived seam deliberately does not claim pipe creation, `cmdPipeList`,
DEM `50:47/48` success, ambient process launching, or a native guest trace.
Those remain separate whole-owner packages. The Queue-selected successor is
Guest DOS multi-program execution closure; its first S is a source/ABI/gate
audit before any EXEC or trace implementation.
