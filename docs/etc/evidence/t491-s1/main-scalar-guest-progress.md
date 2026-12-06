# T491 S1 current guest comparison — incomplete

## Question and inputs

Continue A-03 on main 1e836df38, comparing the current baseline with the
diagnostic compact same-page word read/write candidate. Production code and
the D5D36B27-D90B-45A2-9ED4-59657AE6EC8B formal release remain unchanged.
This is not production admission or a completed performance verdict.

The candidate uses the current CCPU build parameters and link inputs, replacing
only the diagnostic ccpusas4 object. Both arms use the same diagnostic frontend
EndPaint recorder; its cost is included. Each runtime has an independent package
identity. Current window_frame.c is retained. The archived fixed-cursor Win31
operation protocol is reused, with current package/test-copy helpers.

## Observations

Evidence root: build/t491-scalar-guest. Four samples (two alternating Win31
pairs) completed normal exit and all five content-hash endpoints. Timing is
milliseconds to the recorded complete paint, not physical display latency:

| Pair / arm | Startup | Open | Menu | Cancel | Close |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1 baseline | 14462.519 | 332.918 | 270.968 | 316.861 | 289.308 |
| 1 candidate | 13026.590 | 397.362 | 227.432 | 274.387 | 844.525 |
| 2 candidate | 5918.788 | 386.686 | 275.877 | 275.282 | 337.108 |
| 2 baseline | 5548.763 | 339.054 | 385.687 | 380.913 | 380.407 |

Mixed directions and two pairs do not establish a general speedup. No failed
sample is replaced or counted in these values.

Third-pair baseline win31-19060d81b3d2477aab9e02bb4bea931c and candidate
win31-95ec8ca115e34dd9b477eecbd6ac87bf both reached P0 through P6, including
the target-window close, but failed normal Windows exit within 90000ms.
Both matrix receipts say `Runtime observer timed out`. Their frontend traces
lack complete-close receipts and the unchanged analyzer rejects them. Neither
is accepted as a performance sample. The failure is not unique to the candidate;
its root cause is still unproved.

Subsequent baseline exit diagnostic win31-dc23caa628164e81aa31d784ded6d289
did not start a guest: native preflight found private desktop available,
MIDI=1, WAV=0, required=9, missing=8. A repeated elevated native preflight
in environment-recheck.txt returned the same result, exit42. Both earlier
timeout samples had WAV=1 at launch; the later missing endpoint does not prove
their cause. The owner has been asked to restore audio redirection.

## Resume and limitations

The independent exit diagnostic enables the existing W31_EXIT_RETURN_TRACE
and binds W31_INSTALL to the owned copy, recording whether ExitWindows was
reached and whether it returned. Its compile-only check passes. The runtime
diagnostic remains unexecuted after the failed preflight. Its longer observation
deadline is for diagnosis, not replacement of a failed measurement sample.

No job is intentionally left running from these attempts. Win31 pairs4/5 and
all Win95 pairs remain unexecuted. Preserve initial failures and the four valid
samples; diagnose exit before resuming further Win31 measurement. The final
receipt must reconcile runtime identities, protocol/source hashes and raw
traces before any candidate disposition. S1 and A-03 remain open.

No tracked source, original guest, mirror or formal publication changes in this
checkpoint. Mirror increment:0 points/0 lines. This record does not supersede
the completed [microbenchmark checkpoint](main-scalar-resume.md).

Superseded for current disposition by the [completed bounded comparison](main-scalar-guest-decision.md). Initial failures above remain evidence.
