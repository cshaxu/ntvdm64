#include <windows.h>
#include <rpc.h>
void *__RPC_USER MIDL_user_allocate(size_t bytes) { return HeapAlloc(GetProcessHeap(),0,bytes); }
void __RPC_USER MIDL_user_free(void *object) { if(object)HeapFree(GetProcessHeap(),0,object); }
