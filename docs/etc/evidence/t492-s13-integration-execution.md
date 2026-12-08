# T492 S13 integration execution

The reference is the [S12 unfiltered run](t492-s12-final-verification.json)
on package `072A06B4-91F0-4023-954E-D83A35BBD23D`. It passed 30 gates
in 1,392.065 seconds, including 136.752 seconds for the unit gate. Meeting
600 seconds requires removing 792.065 seconds from the critical path.
Individual gates can change shape only when their independent behavior and
cleanup witnesses remain identifiable. All 597 unit executions stay in
both delivery modes.

## DIR audit

The [candidate index](t492-s12-integration-index.tsv) is the scan order.
Nine of 182 candidates have an initial caller and behavior disposition.

| Entry | Verified caller and disposition |
| --- | --- |
| `check-nesticle-frames.mjs` | The DOS4GW gate uses the pixel oracle. Retain the frame evidence and distinguish it from process/window existence. |
| `frontend-chain-plan.mjs` | The continuous and twelve-target chain runners share the preparation logic. Retain as support. Compare the two callers' state and final-close assertions before deciding their own test scope. |
| `prepare-guest-probe-copy.mjs` | Desktop, audio, editor and driver runners use the isolated copy and ownership checks. Retain the ownership boundary. Share a prepared install only where no scenario requires pristine configuration. |
| `prepare-guest-probes.mjs` | Prepared Windows and WOW guest probes use its two fixture builders. Retain as shared preparation and account for its build time separately from guest execution. |
| `run-prepared-windows-desktop.mjs` | Desktop, audio and driver workloads already share this entrypoint. Retain separate ready, case-completion and exit witnesses when combining workloads. |
| `verify-application-search.mjs` | Focused real launcher and image-identity test. Keep the handoff witness for candidate selection, and compare the exhaustive search cases with the library and launcher units before any consolidation. |
| `verify-broker-io-handoff.mjs` | Full retains nested window handoff. Native and nested console are focused variants. Preserve distinct frontend and worker ownership and actual I/O; the marker set, not the suite name, determines overlap. |
| `verify-broker-retirement.mjs` | Full checks the package-scoped retirement path and absence of previous users. Keep the fresh runtime condition for true final-close assertions. |
| `verify-chain-input-driver.mjs` | Focused native fixture for the test input driver, including rejection of a missing readiness marker. Keep with fixture validation; its assertions do not certify guest input. |

## P1 COMPAT95 DOS version matrix

The old Full gate created twelve fresh runtimes for four file names and
three boot configurations. Only the original DOS version provider,
COMPAT95 activation and the existing SETVER conflict require separate
starts. The test now starts one private session per configuration. Its
authored DOS executor supplies the same four exact file paths to INT 21h
EXEC and moves the unchanged version probe's output to a distinct file
after each successful return. A shared absolute directory keeps the
FORCEDOS command tail within its limit. The runner requires all four
records, the expected ordering and a zero exit in each session.

The focused run used the published package, unchanged `DOSVER.COM` and
published `COMPAT95.SYS`. All twelve AH=30h, AX=3306h and provider-presence
records match the retained original twelve-start run field for field.
The three-session runner took 30.000 seconds in isolation. In the standard
targeted entrypoint, the complete COMPAT95 gate took 35.885 seconds versus
121.440 seconds in S12, a reduction of 85.555 seconds (70.5%). The second
run also matched all twelve original observations. The targeted run passed
all 597 units (153.462 s), COMPAT95 (35.885 s) and FATADD (174.116 s) in
424.338 s end to end. Runtime image hashes match the S12 release. This is
a scoped receipt, with the unfiltered Full timing still pending.
