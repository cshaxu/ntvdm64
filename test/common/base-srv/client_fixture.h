#pragma once
#include "common/rpc/connection_interface.h"
#include "common/base-srv/base_rpc_client_interface.h"

/* The real role client borrows its connection here. Tests can separately
 * invalidate the view and signal a failure before or during a reply. */
static common_rpc_connection common_base_srv_test_expected;
static BOOL common_base_srv_test_offline;
static DWORD common_base_srv_test_latched;
common_rpc_connection common_base_srv_client_control_connection(HANDLE *server)
{
    common_rpc_connection view=common_base_srv_test_expected;
    if(server)*server=NULL;
    if(common_base_srv_test_offline)view.binding=NULL;
    return view;
}
DWORD common_base_srv_client_failure(DWORD error) { return common_base_srv_test_latched ? common_base_srv_test_latched : error; }
