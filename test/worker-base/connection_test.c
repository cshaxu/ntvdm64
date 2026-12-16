#include "worker-base/connection.h"
#include "common/base_srv/base_rpc_client.h"
#include "common/protocol/frontend_protocol.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition) do { \
    if (!(condition)) { fprintf(stderr, "line %d: %s\n", __LINE__, #condition); exit(1); } \
} while (0)

static DWORD expected[2], phase, transitions, waits;
static DWORD transition_error, wait_error;
static HANDLE owned[3];

/* Other connection entry points share this object file. An unexpected call
 * would bypass the two providers that this fixture controls. */
DWORD OpenNtBaseClientConnectCurrent(void) { abort(); }
void OpenNtBaseClientDisconnectCurrent(void) { abort(); }
DWORD OpenNtBaseClientWorkerControls(HANDLE *server,HANDLE *shutdown,HANDLE *console_close,HANDLE *wow_task_close) { abort(); }
DWORD OpenNtBaseClientTakeWowTaskClose(uint64_t *identity) { abort(); }
DWORD WINAPI OpenNtBaseClientFailWowTaskClose(uint64_t identity) { abort(); }
DWORD OpenNtBaseClientWatchBroker(void (*lost)(void *),void *context) { abort(); }
void OpenNtBaseClientStopBrokerWatch(void) { abort(); }
DWORD OpenNtBaseClientWorkerShutdownEvent(HANDLE *shutdown) { abort(); }
DWORD OpenNtBaseClientRequestParticipantExit(void) { abort(); }
DWORD OpenNtBaseClientRequestConsoleExit(void) { abort(); }
DWORD OpenNtBaseClientWorkerIoReleaseEvent(HANDLE *release) { abort(); }
DWORD OpenNtBaseClientWorkerIoCheckpoint(DWORD reason,DWORD request,DWORD *decision) { abort(); }

static BOOL is_open(HANDLE handle)
{
    DWORD flags;
    return GetHandleInformation(handle,&flags)!=FALSE;
}

DWORD OpenNtBaseClientWorkerIoTransition(DWORD operation)
{
    CHECK(transitions<ARRAYSIZE(expected) && expected[transitions++]==operation);
    if(operation==WORKER_IO_RELEASE_BEGIN || operation==WORKER_IO_RELEASED) {
        for(unsigned i=0;i<ARRAYSIZE(owned);++i)
            if(owned[i])CHECK(is_open(owned[i])==(operation==WORKER_IO_RELEASE_BEGIN));
    }
    return operation==phase ? transition_error : ERROR_SUCCESS;
}

DWORD OpenNtBaseClientWaitFrontend(HANDLE *pipe,HANDLE *peer,DWORD *generation,HANDLE *ready)
{
    CHECK(transitions==1 && expected[0]==WORKER_IO_ACQUIRE && !*pipe && !*peer && !*ready);
    ++waits;
    if(wait_error)return wait_error;
    for(unsigned i=0;i<ARRAYSIZE(owned);++i) {
        owned[i]=CreateEventW(NULL,FALSE,FALSE,NULL);
        CHECK(owned[i]);
    }
    *pipe=owned[0];
    *peer=owned[1];
    *ready=owned[2];
    *generation=41;
    return ERROR_SUCCESS;
}

int main(void)
{
    HANDLE pipe=NULL,peer=NULL,ready=NULL;
    DWORD generation=0;
    CHECK(worker_base_io_open(&pipe,&peer,&ready,NULL)==ERROR_INVALID_PARAMETER);
    CHECK(worker_base_io_close(&pipe,&peer,&ready)==ERROR_INVALID_PARAMETER);
    CHECK(!transitions && !waits);

    expected[0]=phase=WORKER_IO_ACQUIRE;
    transition_error=ERROR_ACCESS_DENIED;
    CHECK(worker_base_io_open(&pipe,&peer,&ready,&generation)==ERROR_ACCESS_DENIED);
    CHECK(transitions==1 && !waits && !pipe && !peer && !ready && !generation);

    transitions=0;
    transition_error=0;
    wait_error=ERROR_TIMEOUT;
    CHECK(worker_base_io_open(&pipe,&peer,&ready,&generation)==ERROR_TIMEOUT);
    CHECK(transitions==1 && waits==1 && !pipe && !peer && !ready && !generation);

    transitions=0;
    wait_error=0;
    CHECK(worker_base_io_open(&pipe,&peer,&ready,&generation)==ERROR_SUCCESS);
    CHECK(transitions==1 && waits==2 && pipe==owned[0] && peer==owned[1] && ready==owned[2] && generation==41);
    CHECK(worker_base_io_open(&pipe,&peer,&ready,&generation)==ERROR_INVALID_PARAMETER);
    CHECK(transitions==1 && waits==2);

    transitions=0;
    expected[0]=phase=WORKER_IO_RELEASE_BEGIN;
    expected[1]=WORKER_IO_RELEASED;
    transition_error=ERROR_BUSY;
    CHECK(worker_base_io_close(&pipe,&peer,&ready)==ERROR_BUSY);
    CHECK(transitions==1 && pipe==owned[0] && peer==owned[1] && ready==owned[2]);

    transitions=0;
    phase=WORKER_IO_RELEASED;
    transition_error=ERROR_BROKEN_PIPE;
    CHECK(worker_base_io_close(&pipe,&peer,&ready)==ERROR_BROKEN_PIPE);
    CHECK(transitions==2 && !pipe && !peer && !ready);
    CHECK(worker_base_io_close(&pipe,&peer,&ready)==ERROR_INVALID_PARAMETER);
    CHECK(transitions==2);
    /* The pipe is required. Peer and readiness are independently optional. */
    transition_error=0;
    for(unsigned mask=0;mask<4;++mask) {
        transitions=0;
        pipe=owned[0]=CreateEventW(NULL,FALSE,FALSE,NULL);
        peer=owned[1]=(mask&1) ? CreateEventW(NULL,FALSE,FALSE,NULL) : NULL;
        ready=owned[2]=(mask&2) ? CreateEventW(NULL,FALSE,FALSE,NULL) : NULL;
        CHECK(pipe && (!(mask&1) || peer) && (!(mask&2) || ready));
        CHECK(!worker_base_io_close(&pipe,&peer,&ready));
        CHECK(transitions==2 && !pipe && !peer && !ready);
    }
    puts("PASS worker I/O acquisition and ordered handle release");
    return 0;
}
