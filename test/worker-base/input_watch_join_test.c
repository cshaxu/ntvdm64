#include "worker-base/input_watch.h"
#include "../support/thread_join_fixture.h"
static void delete_lock(CRITICAL_SECTION *lock) { (void)lock; }
#define DeleteCriticalSection delete_lock
#include "native-input-watch-owner.inc"
#include "native-input-watch-join.inc"

int main(void)
{
    static worker_base_input_watch watch;
    unsigned i;
    watch.local_stop=watch.thread=watch.source=watch.readiness.wake=watch.readiness.rearm=(HANDLE)1;
    for(i=0;i<2;++i) {
        reset_join();signal_ok=i!=0;join_result=i==1 ? WAIT_FAILED : WAIT_OBJECT_0;
        if(!setjmp(fatal)){worker_base_input_watch_destroy(&watch);CHECK(0);}
        CHECK(!closed && !freed && signals==1 && waits==i);
    }
    reset_join();worker_base_input_watch_destroy(&watch);CHECK(freed==1 && closed==5);
    ZeroMemory(&watch,sizeof(watch));
    reset_join();worker_base_input_watch_destroy(&watch);CHECK(freed==1 && !closed && !waits);
    puts("PASS input-watch join ownership");
    return 0;
}
