/* Capture the caller's scope or validate one selected dependency. */
#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include "ntsrv-exe/transport/rpc_security.h"

typedef DWORD (WINAPI *scope_test_fn)(broker_rpc_scope *);

int wmain(int argc,WCHAR **argv)
{
    broker_rpc_scope scope;
    WCHAR endpoint[128];
    DWORD error = ERROR_SUCCESS;
    if (argc != 2 && argc != 3) return 2;
    if (argc == 3 && !_wcsicmp(argv[1],L"check")) {
        wprintf(L"image-error=%lu\n",broker_package_check_image(argv[2]));
        return 0;
    }
    if (argc == 3) {
        HMODULE module = LoadLibraryW(argv[2]);
        scope_test_fn capture;
        if (!module) return 6;
        capture = (scope_test_fn)(ULONG_PTR)GetProcAddress(module, "TestPackageIdentity");
#ifndef _WIN64
        if (!capture) capture = (scope_test_fn)(ULONG_PTR)GetProcAddress(module, "_TestPackageIdentity@4");
#endif
        if (capture) error = capture(&scope);
        FreeLibrary(module);
        if (!capture) return 7;
    } else if (!broker_rpc_capture_scope(&scope)) {
        error = GetLastError();
    }
    if (error != ERROR_SUCCESS) {
        wprintf(L"identity-error=%lu\n",error);
        return !_wcsicmp(argv[1],L"reject") ? 0 : 3;
    }
    if (_wcsicmp(argv[1],L"accept"))return 4;
    if (swprintf_s(endpoint,128,BROKER_RPC_ENDPOINT_FORMAT,scope.session,
            (ULONG)scope.logon.HighPart,scope.logon.LowPart,scope.package_id)<0)return 5;
    wprintf(L"identity=%ls endpoint=%ls\n",scope.package_id,endpoint);
    return 0;
}
