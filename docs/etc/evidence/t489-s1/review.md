# T489 S1 — five-item final disposition

Owner approved closure on 2026-12-03 after reviewing the read-only findings
and declining a semantic change to the original XP directory timestamp path.
Investigation source HEAD b508876197c80ab997cdf2d43496a22ef340275c differs from
admission only in documentation. Product package remains the accepted T487
BAB976BD-60C6-4DEA-B309-CCA6B2F07700. Raw inputs, failures, controls, screenshots,
candidate counts and process cleanup receipts are in build/t489.

| Item | Evidence and conclusion | Final disposition |
| --- | --- | --- |
| Shell nested exception | Current Adapter, Native, AdapterOuter and NativeOuter probes exit0. Current adapter passes all three XP arguments and restores TLS during outer unwind. Earlier native-only inner-catch/resume also failed in Windows.Storage. | No product repair; retain the native diagnostic boundary, not a claim that inner-catch/resume is safe. |
| sevid019 bulk odd-target copy | The original bulk count/decrement issue remains. Current CCPU move operations use scalar stores; registered bulk pointers are not invoked by that provider. Historical 28/56 oracle is not claimed freshly rerun. | Retain latent original bulk-source defect; do not expand the current production path to repair unused algorithms. Revalidate before any future bulk activation. |
| DOS directory timestamps | Current DOSONLY guest DIR renders1970/2108 timestamps as invalid14/16/89, while1980/2026 are correct. Native conversion fails with87 and leaves output words untouched. Both original XP search-output routines ignore failure. | Owner accepts the original XP boundary. Withdraw the proposed1980 fallback: it changes semantics, unlike LFN which also reports an error. No production change. Historical literal parameter-error text was not newly reproduced. |
| DOS4GW1.97 long PATH | Same original hashes; controlled88-character PATH passes actual NESticle menu/Escape frames.1023-character PATH fails at relative6F12 with #GP. Initial inherited-environment R6009 is a separate failed attempt. | Original guest limitation remains; explicit caller-selected short PATH only. No CPU workaround, silent environment truncation or guest patch. |
| COMMAND large environment | XP source and current original binary save BX on stack, POP AX and compare against AX after the environment service. This replaces old reads of freed INIT EnvSiz. Eight controlled/ inherited environment cases execute the independent echo marker and exit1, including low/HIGH8192 and HIGH16384/24576 padding. | Old comparison defect superseded by XP. Retain the separate original post-shrink INIT error-path risk; normal startup passes do not prove low-memory safety. |

Current original COMMAND SHA256 is
1a06fd74cead8820da111c42312a517aa239931f6bdc8c5fe8f586bc7e1a4ace;
historical failing COMMAND was908a77ac617c2d741f0aa1b73f73973dcf29adc91f092e5bcb02173c8c732c43.
The current binary's02D0 service sequence contains
`C4 C4 54 0F 58 3B D8 76 0D`, agreeing with the XP stack-saved comparison.
The initial large-environment trial used incorrectly joined observer arguments;
its search-directory warning is preserved, not attributed to EnvSiz. Exact
ArgumentList controls distinguish this from a product failure.

## Test runner correction and retained evidence

The current Shell runner originally failed in hash recording before execution.
Its freshly built probes were run directly for investigation. The closure
changes only that runner's Get-FileHash call to explicit -LiteralPath, then
reruns its Adapter and Native entrypoints. Both must record three input hashes
and exit0; see result.json. No new test subsystem or product logic is added.

[Completion checks](completion-check.json) and [input hashes](current-inputs.json)
preserve the narrow raw-result checks. They do not certify any unexecuted Full,
unknown Windows internal cause, dormant bulk algorithm or guest error path.
The source and isolated runtime manifests, date API probe and guest reports
remain in build/t489. This report supersedes its preliminary read-only-review.md
recommendation to repair dates: that recommendation was withdrawn after the
owner's original-XP-semantics review. The candidate never touched production.
