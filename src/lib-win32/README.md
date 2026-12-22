# Windows services (layer A)

Select only the providers a consumer needs. This library has no dependency
on product manifests, RPC operations, command policy or worker state.

* File, handle, thread and CRT support expose platform primitives. Callers
  own lifetime policy. Pipe and RPC operations drain pending requests before
  returning caller-owned storage, including on cancellation.
* Process observation samples identities, parentage, exit and Console
  membership. Process launch manages attribute lists and commits or releases
  a newly created, unreturned child. Consumers call Windows creation APIs
  directly and decide their own admission and observation policy.
* Process image code resolves candidates in the order supplied by its
  caller and reads image and resource metadata. The launcher chooses the
  suffix order. Package identity and acceptance belong to the consumer.
* The retained process-hook sources include MinHook and its license notices.
  Helper admission and execution share one system-rundll32 command parser.
  Test-only observer support lives under test/support/process-hook.
  Delivery verifies package integrity independently of source provenance.

The six native release images select objects from the same x64 Ninja graph
in [tools/build/win32](../../tools/build/win32). Each consumer refreshes
its selected inputs under the graph lock. A separate x86 graph is required
by the ABI. Fixtures may compile providers with test-specific definitions.
