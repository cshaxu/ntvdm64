#pragma once
#include <stdio.h>
#include <assert.h>
#include "session_fixture.h"
#ifdef NDEBUG
#error This fixture requires assertions.
#endif

static void ntcon_exe_test_open_input(ntcon_exe_frontend_session *s)
{
    s->input_ready=CreateEventW(NULL,TRUE,FALSE,NULL);
    assert(s->input_ready && !ntcon_exe_input_begin(s));
}

static void ntcon_exe_test_close_input(ntcon_exe_frontend_session *s)
{
    ntcon_exe_input_dispose(s);
    CloseHandle(s->input_ready);
}
static DWORD ntcon_exe_test_receive_records(ntcon_exe_frontend_session *s,compat_console_io_input *records,DWORD size)
{
    compat_console_io_request q={.operation=COMPAT_CONSOLE_IO_READ_INPUT,.state.count=size};
    compat_console_io_reply r={.data=(BYTE *)records};
    assert(!ntcon_exe_input_op(s,&q,&r));
    assert(r.bytes==sizeof(*records)*r.state.count);
    return r.state.count;
}
