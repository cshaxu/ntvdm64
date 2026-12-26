# SoftPC shared components and their consumers

First [queue](../states/QUEUE.md) candidate. Admission through
[Current](../states/CURRENT.md) only. Pin the then-current reviewed SoftPC
commit. Check source policy, upstream relative paths and the diff against
the current four trees. Import src and test together, byte for byte, for
lib, kvm, emulator, x86-debug and ibmpc-product. Ten trees, five pairs.
Do not require a sibling checkout at build, test or runtime.

Reconcile toolchains and dependencies before selecting production consumers.
Review Lib and KVM duplication, emulator lifecycle with NTSRV retaining
ownership, debugger boundaries and product hotkeys separately. Preserve
CAI for Console and CAI, CAF and CAM for Window. Do not automatically expose
SoftPC-only commands. Remove proven duplicates without displacing them.
Compare startup, input and display before delivery through the new suites.
