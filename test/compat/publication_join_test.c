#include "compat/include/publication.h"
#include "../support/thread_join_fixture.h"
static void delete_lock(CRITICAL_SECTION *lock) { (void)lock; }
#define DeleteCriticalSection delete_lock
#include "native-publication-owner.inc"
static void *released[2];
static BOOL record_free(HANDLE heap,DWORD flags,void *object)
{
    if(freed<2)released[freed]=object;
    return free_owner(heap,flags,object);
}
#undef HeapFree
#define HeapFree record_free
#include "native-publication-join.inc"

int main(void)
{
    static worker_base_publication publisher;
    unsigned i;
    publisher.stop=publisher.thread=(HANDLE)1;
    publisher.pending=(BYTE*)1;
    for (i=0;i<2;++i) {
        reset_join();signal_ok=i!=0;join_result=i==1 ? WAIT_FAILED : WAIT_OBJECT_0;
        if(!setjmp(fatal)){worker_base_publication_destroy(&publisher);CHECK(0);}
        CHECK(!closed && !freed && publisher.pending && signals==1 && waits==i);
    }
    reset_join();worker_base_publication_destroy(&publisher);CHECK(freed==2 && closed==2 && released[0]==publisher.pending && released[1]==&publisher);
    puts("PASS publication join ownership");
    return 0;
}
