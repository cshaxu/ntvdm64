# S23 desktop and audio prerequisite classification

Owner request after P54: mark tests that need an active desktop connection
so an unavailable desktop or RDP audio endpoint is checked before repeating
product debugging. This is a test-harness change, not a sound-device repair.

The maintained inventory is [test/environment-requirements.json](../../../../test/environment-requirements.json).
It enumerates all 32 current Full gates and the standalone test families.
Capabilities are private desktop creation, active input desktop access, real
Clipboard access, compatible WAV output and MIDI output. Private desktop
tests do not automatically require foreground RDP. Installed Win31 Wave/MIDI
drivers add an audio prerequisite; the Win95 fixture retains its sound drivers.

The existing console-startup observer checks capabilities without launching
the product, switching desktops, moving the pointer, reading or clearing the
Clipboard, or playing audio. Full and the desktop/audio/clipboard/Win16 probe
entrypoints reuse it. Missing requirements produce an environment-blocked
non-pass. A body failure remains recorded; a second capability check can mark
environment-changed without replacing the original error or proving causality.
Ready capabilities are not runtime acceptance and can change during a test.

## Verification

Build-owned evidence: build/t485-s23/environment-tags.
The observation-tools compile produced the updated observer object. Its first
shared-output link failed with LNK1104 because the executable was occupied;
the wrapper exit file was not accepted as success. The same object linked to
a test-owned output using the same kernel32/user32/dbghelp libraries. No
unrelated running observer was terminated.

The owned observer and test-framework checks completed with exit 0 in
results2/result.json. Checks cover native masks 0/1/8/24/31, invalid mask 32,
all 32 inventory names, parsing all modified PowerShell entrypoints, blocking
the body when prerequisites fail, preserving a body error when capabilities
subsequently disappear, and installed-guest audio classification. Native
missing-capability results are valid prerequisite results, not product passes.
The failed first launch and shared-link failure remain in the evidence root.

P54's final-package 32/32 evidence remains unchanged. P55 rebuilt the shared
observation-tools output successfully (build/t485-s23/p55/observer-build.log)
before starting its required ten-file Full checkpoint. Its live results
already record prerequisite tags and passing Win31 standard/enhanced gates;
the final consolidated P55 run subsequently completed32/32. Its Win95 failure
occurred with ready capabilities and was separately traced to the observer's
20second initial marker deadline; the marker required28.703seconds. That wait
now uses the remaining declared case budget, without weakening the fullscreen
or input assertions. The dedicated retry passed. An old observer is rejected
rather than silently treated as a valid preflight. Commit/push remain pending.
