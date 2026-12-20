#include "wow_default_message_bindings.h"
#include <stdio.h>

#define CHECK(c) do { if (!(c)) ++failures; } while (0)

static BOOL member(const WORD *list, UINT value)
{
    while (*list)
        if (*list++ == value) return TRUE;
    return FALSE;
}

int main(void)
{
    unsigned failures = 0;
    const WORD *server = gawDefWindowMsgs, *client = gawDefWindowSpecMsgs;
    CHECK(member(server, WM_SETTEXT));
    CHECK(!member(server, WM_GETTEXT));
    CHECK(!member(server, WM_GETTEXTLENGTH));
    CHECK(member(client, WM_GETTEXT));
    CHECK(member(client, WM_GETTEXTLENGTH));
    CHECK(member(client, WM_CTLCOLOREDIT));
    CHECK(!member(server, WM_CTLCOLOREDIT));
    CHECK(member(server, WM_CONTEXTMENU));
    CHECK(!member(client, WM_CONTEXTMENU));
    CHECK(!member(server, WM_APP) && !member(client, WM_APP));
    CHECK(!member(server, (UINT)-1) && !member(client, (UINT)-1));
    CHECK(!member(server, 0) && !member(client, 0));
    printf("default_messages_failures=%d\n", failures);
    return failures != 0;
}
