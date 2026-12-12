# C-VID templates

The worker configures the new tree into its private generated/cvidc directory.
The XP tree is for independent verification only. Both trees use the same
renderer. A frame argument counts IUH slots, an enter argument counts bytes,
and clear takes bytes followed by the number of IUH slots to initialize.
Only normal entries bind storage. Continuations stay in the rule body.

Edit the new tree only. Do not check in generated C files. The metadata
reader renders all 34 units before reading sinit011 through sinit013. Both
the worker and the metadata reader consume that same output. Independent
tests render into disposable build directories and compare the two sets
against fixed XP blob IDs and P5 post-image hashes. For intentional behavior
changes, update the adapted test expectation separately from the historical
P5 evidence. Never update an XP pin to make a mismatch pass.

Independent checks from the repository root:

    node --test test/support/cvid-templates.test.mjs test/support/cvid-local-storage.test.mjs
    git diff --no-index --no-renames -U0 src/mvdm-templates/original src/mvdm-templates/new
    git diff --no-index --no-renames --numstat src/mvdm-templates/original src/mvdm-templates/new

A diff exit of 1 means differences. Count hunk headers and sum additions
and deletions. At P5 the templates have 82 hunks (+95/-93) across 12 paths.
The expanded physical comparison had 2229 points (+1180/-2208). These are
alternative measures of the same edits. Do not add them together.
