#include "worker-base/channel_interface.h"
#include "common/base-srv/base_rpc_client_interface.h"
#include "common/protocol/frontend_protocol_interface.h"
#include <stdio.h>
#include <stdlib.h>

#define WORKER_BASE_TEST_CHECK(condition) do { \
    if (!(condition)) { fprintf(stderr, "line %d: %s\n", __LINE__, #condition); exit(1); } \
} while (0)

static DWORD worker_base_test_expected[2], worker_base_test_phase, worker_base_test_transitions, worker_base_test_waits;
static DWORD worker_base_test_transition_error, worker_base_test_wait_error;
static HANDLE worker_base_test_owned[3];

static BOOL worker_base_test_is_open(HANDLE handle)
{
    DWORD flags;
    return GetHandleInformation(handle,&flags)!=FALSE;
}

DWORD common_base_srv_client_worker_io_transition(DWORD operation)
{
    WORKER_BASE_TEST_CHECK(worker_base_test_transitions<ARRAYSIZE(worker_base_test_expected) && worker_base_test_expected[worker_base_test_transitions++]==operation);
    if(operation==COMMON_PROTOCOL_WORKER_IO_RELEASE_BEGIN || operation==COMMON_PROTOCOL_WORKER_IO_RELEASED) {
        for(unsigned i=0;i<ARRAYSIZE(worker_base_test_owned);++i)
            if(worker_base_test_owned[i])WORKER_BASE_TEST_CHECK(worker_base_test_is_open(worker_base_test_owned[i])==(operation==COMMON_PROTOCOL_WORKER_IO_RELEASE_BEGIN));
    }
    return operation==worker_base_test_phase ? worker_base_test_transition_error : ERROR_SUCCESS;
}

DWORD common_base_srv_client_wait_frontend(HANDLE *pipe,HANDLE *peer,DWORD *generation,HANDLE *ready)
{
    WORKER_BASE_TEST_CHECK(worker_base_test_transitions==1 && worker_base_test_expected[0]==COMMON_PROTOCOL_WORKER_IO_ACQUIRE && !*pipe && !*peer && !*ready);
    ++worker_base_test_waits;
    if(worker_base_test_wait_error)return worker_base_test_wait_error;
    for(unsigned i=0;i<ARRAYSIZE(worker_base_test_owned);++i) {
        worker_base_test_owned[i]=CreateEventW(NULL,FALSE,FALSE,NULL);
        WORKER_BASE_TEST_CHECK(worker_base_test_owned[i]);
    }
    *pipe=worker_base_test_owned[0];
    *peer=worker_base_test_owned[1];
    *ready=worker_base_test_owned[2];
    *generation=41;
    return ERROR_SUCCESS;
}

int main(void)
{
    HANDLE pipe=NULL,peer=NULL,ready=NULL;
    DWORD generation=0;
    WORKER_BASE_TEST_CHECK(worker_base_channel_open(&pipe,&peer,&ready,NULL)==ERROR_INVALID_PARAMETER);
    WORKER_BASE_TEST_CHECK(worker_base_channel_close(&pipe,&peer,&ready)==ERROR_INVALID_PARAMETER);
    WORKER_BASE_TEST_CHECK(!worker_base_test_transitions && !worker_base_test_waits);

    worker_base_test_expected[0]=worker_base_test_phase=COMMON_PROTOCOL_WORKER_IO_ACQUIRE;
    worker_base_test_transition_error=ERROR_ACCESS_DENIED;
    WORKER_BASE_TEST_CHECK(worker_base_channel_open(&pipe,&peer,&ready,&generation)==ERROR_ACCESS_DENIED);
    WORKER_BASE_TEST_CHECK(worker_base_test_transitions==1 && !worker_base_test_waits && !pipe && !peer && !ready && !generation);

    worker_base_test_transitions=0;
    worker_base_test_transition_error=0;
    worker_base_test_wait_error=ERROR_TIMEOUT;
    WORKER_BASE_TEST_CHECK(worker_base_channel_open(&pipe,&peer,&ready,&generation)==ERROR_TIMEOUT);
    WORKER_BASE_TEST_CHECK(worker_base_channel_close(&pipe,&peer,&ready)==ERROR_INVALID_PARAMETER);
    WORKER_BASE_TEST_CHECK(worker_base_test_transitions==1 && worker_base_test_waits==1 && !pipe && !peer && !ready && !generation);

    worker_base_test_transitions=0;
    worker_base_test_wait_error=0;
    WORKER_BASE_TEST_CHECK(worker_base_channel_open(&pipe,&peer,&ready,&generation)==ERROR_SUCCESS);
    WORKER_BASE_TEST_CHECK(worker_base_test_transitions==1 && worker_base_test_waits==2 && pipe==worker_base_test_owned[0] && peer==worker_base_test_owned[1] && ready==worker_base_test_owned[2] && generation==41);
    WORKER_BASE_TEST_CHECK(worker_base_channel_open(&pipe,&peer,&ready,&generation)==ERROR_INVALID_PARAMETER);
    WORKER_BASE_TEST_CHECK(worker_base_test_transitions==1 && worker_base_test_waits==2);

    worker_base_test_transitions=0;
    worker_base_test_expected[0]=worker_base_test_phase=COMMON_PROTOCOL_WORKER_IO_RELEASE_BEGIN;
    worker_base_test_expected[1]=COMMON_PROTOCOL_WORKER_IO_RELEASED;
    worker_base_test_transition_error=ERROR_BUSY;
    WORKER_BASE_TEST_CHECK(worker_base_channel_close(&pipe,&peer,&ready)==ERROR_BUSY);
    WORKER_BASE_TEST_CHECK(worker_base_test_transitions==1 && pipe==worker_base_test_owned[0] && peer==worker_base_test_owned[1] && ready==worker_base_test_owned[2]);

    worker_base_test_transitions=0;
    worker_base_test_phase=COMMON_PROTOCOL_WORKER_IO_RELEASED;
    worker_base_test_transition_error=ERROR_BROKEN_PIPE;
    WORKER_BASE_TEST_CHECK(worker_base_channel_close(&pipe,&peer,&ready)==ERROR_BROKEN_PIPE);
    WORKER_BASE_TEST_CHECK(worker_base_test_transitions==2 && !pipe && !peer && !ready);
    WORKER_BASE_TEST_CHECK(worker_base_channel_close(&pipe,&peer,&ready)==ERROR_INVALID_PARAMETER);
    WORKER_BASE_TEST_CHECK(worker_base_test_transitions==2);
    /* The pipe is required. Peer and readiness are independently optional. */
    worker_base_test_transition_error=0;
    for(unsigned mask=0;mask<4;++mask) {
        worker_base_test_transitions=0;
        pipe=worker_base_test_owned[0]=CreateEventW(NULL,FALSE,FALSE,NULL);
        peer=worker_base_test_owned[1]=(mask&1) ? CreateEventW(NULL,FALSE,FALSE,NULL) : NULL;
        ready=worker_base_test_owned[2]=(mask&2) ? CreateEventW(NULL,FALSE,FALSE,NULL) : NULL;
        WORKER_BASE_TEST_CHECK(pipe && (!(mask&1) || peer) && (!(mask&2) || ready));
        WORKER_BASE_TEST_CHECK(!worker_base_channel_close(&pipe,&peer,&ready));
        WORKER_BASE_TEST_CHECK(worker_base_test_transitions==2 && !pipe && !peer && !ready);
    }
    puts("PASS worker I/O acquisition and ordered handle release");
    return 0;
}
