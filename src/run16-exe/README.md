# run16

Use `run16 [--id=N] [--wait] target [arguments]`. A supplied internal
launch context takes precedence over the instance option. The target
keeps its argument tail. Text tasks wait for completion. GUI and WOW
normally return after startup. Use --wait to request completion.

admission.c handles options and native image classification. main.c
resolves targets, selects service and Console policy and owns one launch
scope. common/base-srv implements the client transactions. NTSRV owns
worker selection and lifecycle. See the [design](../../docs/design/ARCHITECTURE.md).
