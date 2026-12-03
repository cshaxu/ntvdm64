# S26 sixth file: movemem.asm

Point X07332, original base/ntos/rtl/i386/movemem.asm:798.
Pinned blob801c6486eee1e250330720684088e9c0c75926e4. Current SHA256
2285b072e0e3e141c759e6a39b94a5edbb0a9bfd842052d4449f6e8eaa5faa94.
Nonerror difference1point/1added line before and after; no source edit.

The existing directive `option nokeyword:<sfence>` precedes the original
sfence macro emitting0F AE F8. With the exact production arguments from
tools/build/worker/units.cmake (`/nologo /c /coff /DDBG=0` and the original
SDK include directory), the unmodified pinned original fails assembly:

```
original.asm(798) : error A2085:instruction or register not accepted in current CPU mode
original.asm(800) : fatal error A1008:unmatched macro nesting
original=1 current=0
```

The current file assembles successfully. Evidence and byte-exact input copies:
build/t485-s26/movemem/{original.asm,current.asm,check.cmd,original.log,current.log,check.log}.
This is a modern MASM keyword collision, not an inferred runtime bug. A wrapper
would move a one-line adaptation into an extra build/source mechanism; renaming
the original macro would change more original lines. No algorithm, excluded
branch, #error or #line change. Keep this smallest candidate pending owner
decision; compilation success is not owner retention approval.

Progress6/99 files,11/881 points reviewed;3restored independently delivered,
2partially minimized within8pending residuals;870points not reviewed. File
reduction0points/0lines; cumulative3points/10lines. Non-mvdm878points/32910lines.
No production build/publication needed for this unchanged file. P1 production
delivery20a0cefd2 is pushed; current investigation moves to vdm.c in DIR order.
