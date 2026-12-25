#include "worker-base/input_watch_interface.h"
#include "../support/thread_join_fixture.h"
static void worker_base_test_delete_lock(CRITICAL_SECTION *lock) { (void)lock; }
#define DeleteCriticalSection worker_base_test_delete_lock
#include "worker-base/input_watch.c"

int main(void)
{
    static worker_base_input_watch watch;
    unsigned i;
    watch.stop=watch.thread=watch.source=watch.readiness.wake=watch.readiness.rearm=(HANDLE)1;
    for(i=0;i<2;++i) {
        reset_join();signal_ok=i!=0;join_result=i==1 ? WAIT_FAILED : WAIT_OBJECT_0;
        if(!setjmp(fatal)){worker_base_input_watch_destroy(&watch);CHECK(0);}
        CHECK(!closed && !freed && signals==1 && waits==i);
    }
    reset_join();worker_base_input_watch_destroy(&watch);CHECK(freed==1 && closed==4 && signals==1 && waits==1);
    watch.source=watch.thread=watch.readiness.wake=watch.readiness.rearm=NULL;
    reset_join();worker_base_input_watch_destroy(&watch);CHECK(freed==1 && !closed && !waits && !signals);
    puts("PASS input-watch join ownership");
    return 0;
}
