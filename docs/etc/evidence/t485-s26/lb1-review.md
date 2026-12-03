# File70: lb1.c

The one non-excluded insertion X07790 remains15lines. Original XP text is
otherwise retained. No new source change or exclusion.

wow_original_list_caret_ready reads the original WND.fnid. Its B timer entry
already retains the exact window/task/borrow scope, but this is distinct
from LBIV resource validity: original lboxrare.c frees the lookaside LBIV
then calls NtUserSetWindowFNID(FNID_CLEANEDUP_BIT). Original
xxxLBoxCaretBlinker validates HWND and immediately dereferences pLBIV before
changing the caret. A retained window binding is not evidence that its old
LBIV still exists. The registered predicate prevents entry after original
control cleanup; moving that private-field read into B would violate the
layout boundary. The fnid comparison is the full implementation, not a
second timer registry or lifecycle state machine.

NtUserGetListBoxInfo is the existing synchronous C provider for the retained
LB_GETLISTBOXINFO case. It reads the current borrowed LBIV and returns
itemsPerColumn for multicolumn controls or cMac otherwise. The pinned
kernel/winable2.c xxxGetListBoxInfo performs the same final field selection,
but surrounds it with kernel process attachment, private class validation
and probing. Modern USER owns a different private control object; its public
getter cannot replace access to this original client LBIV. Reentering the
same LB_GETLISTBOXINFO message would recurse into this case. The current
provider uses existing ValidateHwnd/borrow ownership, with no copied table.

Both providers belong next to the original private layout in C. Registering
their addresses in F does not make their algorithms F responsibilities.
Original kernel service admission would introduce process/USER ownership
outside this narrow client scope. Keeping the two small current providers
does not add an outward dependency. Their combined insertion is already
one point; line-number mapping alone is not its justification.

Pending decision: preserve X07790 with the above source/lifecycle boundary
evidence. The P27 product build and control cohort used this unchanged file;
no claim is made of a newly observed queued-caret crash or a new targeted
LB_GETLISTBOXINFO runtime test. This review does not turn those source facts
into fabricated runtime evidence.
