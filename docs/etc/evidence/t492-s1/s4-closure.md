## T492 S4 closure

- [Redirector staging](s4-redirector-shared-stage.json) reduces four physical
  scopes to one, with a fresh observer job, zero users, and a matching file
  inventory at each mode boundary.
- [Console input readiness](s4-redirector-prompt-readiness.json) removes fixed
  pauses in those same four modes while retaining transfer and exit assertions.
- [Runtime cleanup](s4-runtime-cleanup-cost.json) consolidates ownership
  validation and process queries. The package identity refusal tests and
  three real command cases passed.
- [VT fidelity](s4-vt-build.json) builds the verifier through the existing CMD
  fixture entry and its actual native build dependencies. Both producer
  architectures retained their hashes and assertion counts.

Each change was exercised against its baseline and preserves test isolation.
Full verification remains scheduled after S5. The initial S5 inventory is
79 tracked Python paths. The maintained Full runner still directly uses Python
for guest media, DOS4GW frame evidence and NTVDM export-ordinal checks.
