#include "compat/console/publication_interface.h"
#include "compat/console/console_video_interface.h"
#include <stdio.h>
#include <string.h>

static HANDLE compat_console_test_counted_event;
static unsigned compat_console_test_dirty_wakes;
static BOOL WINAPI compat_console_test_count_dirty_wake(HANDLE event)
{
    if (event == compat_console_test_counted_event) ++compat_console_test_dirty_wakes;
    return SetEvent(event);
}

#define SetEvent compat_console_test_count_dirty_wake
#include "../../../src/compat/console/publication.c"
#undef SetEvent

static HANDLE compat_console_test_entered,compat_console_test_unblock,compat_console_test_ack;
static volatile LONG compat_console_test_calls;
static DWORD compat_console_test_values[32],compat_console_test_fail_value;
static LARGE_INTEGER compat_console_test_times[32],compat_console_test_frequency;
static volatile LONG compat_console_test_source_captures;
static DWORD compat_console_test_source_value;
#define COMPAT_CONSOLE_TEST_CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL line %d error %lu\n",__LINE__,GetLastError());return 1;}} while(0)
typedef struct compat_console_test_fixture_copy { compat_console_video_description description;DWORD value; } compat_console_test_fixture_copy;
static DWORD compat_console_test_send_frame(void *context,const void *payload,SIZE_T bytes)
{
    const compat_console_test_fixture_copy *copy=payload;
    LONG index=compat_console_test_calls;(void)context;
    if(index>=32)return ERROR_BUFFER_OVERFLOW;
    compat_console_test_values[index]=copy->value;QueryPerformanceCounter(&compat_console_test_times[index]);
    if(index==0){SetEvent(compat_console_test_entered);WaitForSingleObject(compat_console_test_unblock,INFINITE);}
    if(compat_console_test_values[index]==compat_console_test_fail_value)return ERROR_BROKEN_PIPE;
    if(bytes!=sizeof(*copy) || copy->description.bytes!=sizeof(DWORD))return ERROR_INVALID_DATA;
    InterlockedIncrement(&compat_console_test_calls);ReleaseSemaphore(compat_console_test_ack,1,NULL);return ERROR_SUCCESS;
}
static DWORD compat_console_test_offer(compat_console_worker_base_publication *p,DWORD value)
{
    compat_console_test_fixture_copy copy={0};
    compat_console_video_description *description=&copy.description;copy.value=value;
    description->kind=COMPAT_CONSOLE_VIDEO_TEXT_FRAME;description->width=2;description->height=1;
    description->stride=4;description->bytes=sizeof(value);
    if(value&1)return compat_console_worker_base_publication_submit(p,&copy,sizeof(copy),FALSE);
    compat_console_test_fixture_copy *owned=HeapAlloc(GetProcessHeap(),0,sizeof(copy));
    if(!owned)return ERROR_OUTOFMEMORY;
    *owned=copy;
    return compat_console_worker_base_publication_submit(p,owned,sizeof(copy),TRUE);
}
static DWORD compat_console_test_capture_source(void *context,void **payload,SIZE_T *bytes)
{
    compat_console_test_fixture_copy *copy;
    (void)context;
    if(!payload || !bytes)return ERROR_INVALID_PARAMETER;
    *payload=NULL;*bytes=0;
    copy=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*copy));
    if(!copy)return ERROR_NOT_ENOUGH_MEMORY;
    copy->description.kind=COMPAT_CONSOLE_VIDEO_TEXT_FRAME;copy->description.width=2;
    copy->description.height=1;copy->description.stride=4;copy->description.bytes=sizeof(copy->value);
    copy->value=compat_console_test_source_value;InterlockedIncrement(&compat_console_test_source_captures);
    *payload=copy;*bytes=sizeof(*copy);return ERROR_SUCCESS;
}

static DWORD compat_console_test_offer_dirty_and_explicit(compat_console_worker_base_publication *p)
{
    DWORD error=ERROR_SUCCESS;
    unsigned i,wakes;

    /* Keep the consumer behind its real lock so all signals share one epoch. */
    EnterCriticalSection(&p->lock);
    compat_console_test_dirty_wakes=0;
    compat_console_test_counted_event=p->changed;
    for(i=0;i<32 && !error;++i)error=compat_console_worker_base_publication_signal(p);
    compat_console_test_counted_event=NULL;
    wakes=compat_console_test_dirty_wakes;
    if(!error && wakes==1)error=compat_console_test_offer(p,303);
    LeaveCriticalSection(&p->lock);
    return error ? error : wakes==1 ? ERROR_SUCCESS : ERROR_INVALID_DATA;
}

int main(void)
{
    HANDLE shutdown=CreateEventW(NULL,TRUE,FALSE,NULL);
    compat_console_worker_base_publication *p;DWORD i;LARGE_INTEGER start,end;
    QueryPerformanceFrequency(&compat_console_test_frequency);
    compat_console_test_entered=CreateEventW(NULL,TRUE,FALSE,NULL);compat_console_test_unblock=CreateEventW(NULL,TRUE,FALSE,NULL);
    compat_console_test_ack=CreateSemaphoreW(NULL,0,32,NULL);COMPAT_CONSOLE_TEST_CHECK(shutdown && compat_console_test_entered && compat_console_test_unblock && compat_console_test_ack);
    p=compat_console_worker_base_publication_create(compat_console_test_send_frame,NULL,shutdown);COMPAT_CONSOLE_TEST_CHECK(p);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_worker_base_publication_active(p,TRUE)==0);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_offer(p,1)==0 && WaitForSingleObject(compat_console_test_entered,5000)==WAIT_OBJECT_0);
    QueryPerformanceCounter(&start);
    for(i=2;i<=201;++i)COMPAT_CONSOLE_TEST_CHECK(compat_console_test_offer(p,i)==0);
    QueryPerformanceCounter(&end);
    COMPAT_CONSOLE_TEST_CHECK((end.QuadPart-start.QuadPart)*1000/compat_console_test_frequency.QuadPart<1000);
    SetEvent(compat_console_test_unblock);
    COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(compat_console_test_ack,5000)==WAIT_OBJECT_0);
    COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(compat_console_test_ack,5000)==WAIT_OBJECT_0);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_calls==2 && compat_console_test_values[0]==1 && compat_console_test_values[1]==201);
    COMPAT_CONSOLE_TEST_CHECK((compat_console_test_times[1].QuadPart-compat_console_test_times[0].QuadPart)*1000000/compat_console_test_frequency.QuadPart>=20000);
    /* Dirty policy belongs to the source; an explicit repeat is a new send. */
    COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(compat_console_test_ack,80)==WAIT_TIMEOUT && compat_console_test_calls==2);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_offer(p,201)==0 && WaitForSingleObject(compat_console_test_ack,5000)==WAIT_OBJECT_0 && compat_console_test_calls==3);
    /* Palette/cursor/font differences are represented in the complete
     * descriptor/payload, not just character memory. Change a palette only. */
    {
        compat_console_test_fixture_copy copy={0};
        compat_console_video_description *description=&copy.description;copy.value=201;
        description->kind=COMPAT_CONSOLE_VIDEO_TEXT_FRAME;description->width=2;description->height=1;
        description->stride=4;description->bytes=4;description->palette[0]=123;
        COMPAT_CONSOLE_TEST_CHECK(!compat_console_worker_base_publication_submit(p,&copy,sizeof(copy),FALSE));
        COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(compat_console_test_ack,5000)==WAIT_OBJECT_0 && compat_console_test_calls==4);
    }
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_offer(p,202)==0 && !compat_console_worker_base_publication_active(p,FALSE));
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_calls==5 && compat_console_test_values[4]==202);
    COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(compat_console_test_ack,0)==WAIT_OBJECT_0); /* Drain's real send ack. */
    COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(compat_console_test_ack,60)==WAIT_TIMEOUT && compat_console_test_calls==5);
    COMPAT_CONSOLE_TEST_CHECK(!compat_console_worker_base_publication_active(p,TRUE) && compat_console_test_offer(p,202)==0);
    COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(compat_console_test_ack,5000)==WAIT_OBJECT_0 && compat_console_test_calls==6);
    compat_console_test_fail_value=203;COMPAT_CONSOLE_TEST_CHECK(compat_console_test_offer(p,203)==0);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_worker_base_publication_active(p,FALSE)==ERROR_BROKEN_PIPE);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_test_offer(p,204)==ERROR_BROKEN_PIPE);
    COMPAT_CONSOLE_TEST_CHECK(compat_console_worker_base_publication_active(p,TRUE)==ERROR_BROKEN_PIPE);
    compat_console_worker_base_publication_destroy(p);
    {
        compat_console_test_fixture_copy copy={0};LONG before=compat_console_test_calls;
        copy.description.bytes=4;copy.value=205;
        p=compat_console_worker_base_publication_create(compat_console_test_send_frame,NULL,shutdown);COMPAT_CONSOLE_TEST_CHECK(p);
        COMPAT_CONSOLE_TEST_CHECK(!compat_console_worker_base_publication_submit(p,&copy,sizeof(copy),FALSE) && compat_console_test_calls==before+1);
        COMPAT_CONSOLE_TEST_CHECK(!compat_console_worker_base_publication_submit(p,&copy,sizeof(copy),FALSE) && compat_console_test_calls==before+2);
        copy.description.palette[0]=42;
        COMPAT_CONSOLE_TEST_CHECK(!compat_console_worker_base_publication_submit(p,&copy,sizeof(copy),FALSE) && compat_console_test_calls==before+3);
        COMPAT_CONSOLE_TEST_CHECK(compat_console_worker_base_publication_submit(p,NULL,0,FALSE)==ERROR_INVALID_PARAMETER);
        compat_console_worker_base_publication_destroy(p);
    }
    {
        DWORD before,after;
        COMPAT_CONSOLE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&before));
        for(i=0;i<50;++i){
            p=compat_console_worker_base_publication_create(compat_console_test_send_frame,NULL,shutdown);COMPAT_CONSOLE_TEST_CHECK(p);
            compat_console_worker_base_publication_destroy(p);
        }
        COMPAT_CONSOLE_TEST_CHECK(GetProcessHandleCount(GetCurrentProcess(),&after) && after==before);
        COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(shutdown,0)==WAIT_TIMEOUT);
    }
    {
        LONG before=compat_console_test_calls,uncaptured;
        while(WaitForSingleObject(compat_console_test_ack,0)==WAIT_OBJECT_0) {}
        p=compat_console_worker_base_publication_create(compat_console_test_send_frame,NULL,shutdown);COMPAT_CONSOLE_TEST_CHECK(p);
        COMPAT_CONSOLE_TEST_CHECK(!compat_console_worker_base_publication_set_capture(p,compat_console_test_capture_source,NULL));
        COMPAT_CONSOLE_TEST_CHECK(!compat_console_worker_base_publication_active(p,TRUE));
        uncaptured=compat_console_test_source_captures;
        COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(compat_console_test_ack,80)==WAIT_TIMEOUT && compat_console_test_source_captures==uncaptured);
        compat_console_test_source_value=301;COMPAT_CONSOLE_TEST_CHECK(!compat_console_worker_base_publication_signal(p));
        COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(compat_console_test_ack,5000)==WAIT_OBJECT_0);
        COMPAT_CONSOLE_TEST_CHECK(compat_console_test_calls==before+1 && compat_console_test_values[before]==301 && compat_console_test_source_captures==uncaptured+1);
        compat_console_test_source_value=302;COMPAT_CONSOLE_TEST_CHECK(!compat_console_test_offer_dirty_and_explicit(p));
        COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(compat_console_test_ack,5000)==WAIT_OBJECT_0);
        COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(compat_console_test_ack,5000)==WAIT_OBJECT_0);
        COMPAT_CONSOLE_TEST_CHECK(compat_console_test_calls==before+3 && compat_console_test_values[before+1]==303 && compat_console_test_values[before+2]==302 &&
            compat_console_test_source_captures==uncaptured+2);
        compat_console_test_source_value=304;COMPAT_CONSOLE_TEST_CHECK(!compat_console_worker_base_publication_signal(p));
        COMPAT_CONSOLE_TEST_CHECK(!compat_console_worker_base_publication_active(p,FALSE));
        COMPAT_CONSOLE_TEST_CHECK(WaitForSingleObject(compat_console_test_ack,5000)==WAIT_OBJECT_0);
        COMPAT_CONSOLE_TEST_CHECK(compat_console_test_calls==before+4 && compat_console_test_values[before+3]==304 && compat_console_test_source_captures==uncaptured+3);
        COMPAT_CONSOLE_TEST_CHECK(compat_console_worker_base_publication_signal(NULL)==ERROR_SUCCESS);
        compat_console_worker_base_publication_destroy(p);
    }
    CloseHandle(shutdown);CloseHandle(compat_console_test_entered);CloseHandle(compat_console_test_unblock);CloseHandle(compat_console_test_ack);
    puts("PASS production publisher: latest of200, >=20ms, no-submit idle, explicit repeat, palette-only change, deferred source capture, forced final drain, resume, sticky failed send, 50 stop/join cycles without handle leaks");
    puts("PASS dirty epoch: 32 signals, one wake, explicit frame and dirty capture delivered");
    return 0;
}
