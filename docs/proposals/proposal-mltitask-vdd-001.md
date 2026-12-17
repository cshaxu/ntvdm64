# MLTITASK standard VDD feasibility

The owner requested parallel investigation after [S13](../history/m0-t500-s13-closure.md).
Only [Current](../states/CURRENT.md) admits work. Use private copies
and ignored build prototypes. Leave the deployed pair unchanged.

1. Verify original BOP 58 and the W9XTIMER pattern on real VxD calls.
2. Check IRQ, EOI, late publications, retirement and teardown.
3. Prove COMMAND coverage including 54:08 and 54:0A before removing any hook.
4. Check executor, frontend, memory and input boundaries against XP exports.
5. Report what is demonstrated and what still needs an exception. Only
   proceed to flat mltitask-386 and mltitask-dll siblings when viable.

## S14 P3 owner decision

Use B2 with a single VxD. Exclude Fast BOP and polling. Review COMMAND,
IRQ and the worker together against the [prototype criteria](../etc/evidence/t500-s14.md).
