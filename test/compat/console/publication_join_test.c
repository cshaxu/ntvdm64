#include "compat/console/publication_interface.h"
#include "../../support/thread_join_fixture.h"
static void compat_console_test_delete_lock(CRITICAL_SECTION *lock) { (void)lock; }
#define DeleteCriticalSection compat_console_test_delete_lock
#include "native-publication-owner.inc"
static void *compat_console_test_released[2];
static BOOL compat_console_test_record_free(HANDLE heap,DWORD flags,void *object)
{
    if(freed<2)compat_console_test_released[freed]=object;
    return free_owner(heap,flags,object);
}
#undef HeapFree
#define HeapFree compat_console_test_record_free
#include "native-publication-join.inc"

int main(void)
{
    static compat_console_worker_base_publication publisher;
    unsigned i;
    publisher.stop=publisher.thread=(HANDLE)1;
    publisher.pending=(BYTE*)1;
    for (i=0;i<2;++i) {
        reset_join();signal_ok=i!=0;join_result=i==1 ? WAIT_FAILED : WAIT_OBJECT_0;
        if(!setjmp(fatal)){compat_console_worker_base_publication_destroy(&publisher);CHECK(0);}
        CHECK(!closed && !freed && publisher.pending && signals==1 && waits==i);
    }
    reset_join();compat_console_worker_base_publication_destroy(&publisher);CHECK(freed==2 && closed==2 && compat_console_test_released[0]==publisher.pending && compat_console_test_released[1]==&publisher);
    puts("PASS publication join ownership");
    return 0;
}
