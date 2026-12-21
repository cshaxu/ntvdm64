#pragma once
#include "common/rpc/connection.h"
#include "common/base_srv/base_rpc_client.h"

/* The real role client borrows its connection here. Tests can separately
 * invalidate the view and signal a failure before or during a reply. */
static common_rpc_connection expected;
static BOOL offline;
static DWORD latched;
common_rpc_connection OpenNtBaseClientControlConnection(HANDLE *server)
{
    common_rpc_connection view=expected;
    if(server)*server=NULL;
    if(offline)view.binding=NULL;
    return view;
}
DWORD OpenNtBaseClientFailure(DWORD error) { return latched ? latched : error; }
