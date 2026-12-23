#pragma once
#include <stdio.h>
#include <assert.h>
#include "../integration/ntcon/session_test.h"
#ifdef NDEBUG
#error This fixture requires assertions.
#endif

static void open_input(frontend_session *s)
{
    s->input_ready=CreateEventW(NULL,TRUE,FALSE,NULL);
    assert(s->input_ready && !input_begin(s));
}

static void close_input(frontend_session *s)
{
    input_dispose(s);
    CloseHandle(s->input_ready);
}
static DWORD receive_records(frontend_session *s,console_io_input *records,DWORD size)
{
    console_io_request q={.operation=CONSOLE_IO_READ_INPUT,.state.count=size};
    console_io_reply r={.data=(BYTE *)records};
    assert(!input_op(s,&q,&r));
    assert(r.bytes==sizeof(*records)*r.state.count);
    return r.state.count;
}
