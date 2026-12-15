# Code architecture and performance optimization

The owner assigned architecture and performance work separately from
Windows 9x driver consolidation. [Current](../states/CURRENT.md) defines
the active scope. The first review covers a host execution path. Later
reviews should follow measured cost or demonstrated maintenance problems.

## First review

1. Locate the actual NTCON, NTVDM and NTVWM build inputs. Trace a single
   input, a burst and the resulting display update. Start at console_channel.c,
   frontend-base/channel.c and worker-base/input_watch.c. Verify which paths
   actually use each file. Identify who owns the buffer, the wait, the
   acknowledgement and shutdown. Compare native and guest cases separately.
2. For each candidate record function, callers, branch count, maximum nesting,
   cleanup edges, copied bytes, allocations and waits. For cyclomatic complexity
   use one plus decisions in each selected C function, counting if, loops,
   non-default cases, conditional operators and short-circuit operators.
   State the selected configuration. Check the total across extracted helpers
   as well as the worst function. Report assembly control flow separately.
3. Test whether a wrapper has a distinct role in conversion, error handling,
   synchronization or lifetime. Prefer direct calls within one owner when
   nothing changes. Separate policies with different lifetimes. Preserve
   service authority, acknowledgement order and buffer validity. Do not add
   a generic framework for a single consumer.
4. Freeze package and fixture identities. Measure startup, idle, keystroke
   to visible output, screen bursts and close separately. Compare windowed
   and console modes where available. Use the same input trace, geometry,
   build flags and host conditions. Check output and completion before
   comparing timings. Record sample count, median, tail and variability.
5. Rank candidates by observed cost and maintenance impact. State which
   measurements are unavailable. For each later implementation use alternating
   control and candidate runs, behavior tests, and size and memory comparisons.
   Reject added complexity without demonstrated benefit. Keep structural
   simplification and measured speedups distinct.

## Boundaries

No driver rename, Setup migration or driver release is part of this task.
Do not shift work across a process boundary or into Compat merely to lower
a metric. Retain the XP mirror accounting rules and documented ABI limits.
Any production delivery follows the repository's build and acceptance rules.
