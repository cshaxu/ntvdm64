#include "compat/include/wow_hard_error.h"
#undef NDEBUG
#include <assert.h>

static ULONG_PTR compat_wow_test_values[2]={0x1234,0x5678};
static ULONG compat_wow_test_answer;

static LONG WINAPI compat_wow_test_present(LONG id,ULONG count,ULONG unicode,
                                           PULONG_PTR values,ULONG action,PULONG result)
{
    assert(id==-7 && count==2 && unicode==1 && values==compat_wow_test_values);
    assert(action==3 && result==&compat_wow_test_answer && !*result);
    *result=4;
    return -9;
}

int main(void)
{
    assert(!compat_wow_hard_error_bind(NULL) && GetLastError()==ERROR_INVALID_PARAMETER);
    assert(wow_raise_hard_error(0,0,0,NULL,0,NULL)==(LONG)0xc0000002);
    assert(compat_wow_hard_error_bind(compat_wow_test_present));
    assert(compat_wow_hard_error_bind(compat_wow_test_present));
    assert(!compat_wow_hard_error_bind(wow_raise_hard_error) && GetLastError()==ERROR_ALREADY_EXISTS);
    assert(wow_raise_hard_error(-7,2,1,compat_wow_test_values,3,&compat_wow_test_answer)==-9);
    assert(compat_wow_test_answer==4);
    return 0;
}
