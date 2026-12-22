#include <rpc.h>
#include <stdlib.h>
void *__RPC_USER MIDL_user_allocate(size_t bytes) { return malloc(bytes); }
void __RPC_USER MIDL_user_free(void *object) { free(object); }
