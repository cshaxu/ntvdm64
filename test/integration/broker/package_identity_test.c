/* Capture the caller's scope or validate one selected dependency. */
#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include "ntsrv-exe/transport/rpc_security.h"

typedef DWORD (WINAPI *scope_test_fn)(common_base_srv_broker_rpc_scope *,DWORD);

int wmain(int argc,WCHAR **argv)
{
    common_base_srv_broker_rpc_scope scope;
    DWORD error = ERROR_SUCCESS;
    if (argc>1 && !wcsncmp(argv[1],L"--id=",5)) {
        if(!common_base_srv_broker_parse_id(argv[1],wcslen(argv[1]),&common_base_srv_broker_run16_id))return 87;
        ++argv;--argc;
    }
    if (argc != 2 && argc != 3) return 2;
    if (argc == 3 && !_wcsicmp(argv[1],L"check")) {
        wprintf(L"image-error=%lu\n",common_base_srv_broker_package_check_image(argv[2]));
        return 0;
    }
    if (argc == 3) {
        HMODULE module = LoadLibraryW(argv[2]);
        scope_test_fn capture;
        if (!module) return 6;
        capture = (scope_test_fn)(ULONG_PTR)GetProcAddress(module, "TestInstanceScope");
#ifndef _WIN64
        if (!capture) capture = (scope_test_fn)(ULONG_PTR)GetProcAddress(module, "_TestInstanceScope@8");
#endif
        if (capture) error = capture(&scope,common_base_srv_broker_run16_id);
        FreeLibrary(module);
        if (!capture) return 7;
    } else if (!common_base_srv_broker_rpc_capture_scope(&scope)) {
        error = GetLastError();
    }
    if (error != ERROR_SUCCESS) {
        wprintf(L"identity-error=%lu\n",error);
        return !_wcsicmp(argv[1],L"reject") ? 0 : 3;
    }
    if (_wcsicmp(argv[1],L"accept"))return 4;
    PCWSTR suffix=wcsrchr(scope.endpoint,L'-');
    if(!suffix || wcstoul(suffix+1,NULL,10)!=common_base_srv_broker_run16_id)return 5;
    wprintf(L"identity=%ls endpoint=%ls\n",suffix+1,scope.endpoint);
    return 0;
}
