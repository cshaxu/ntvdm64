// Only the file-identity fixture compiles the real providers with these bindings.
#include <windows.h>
HANDLE WINAPI lib_win32_file_test_open(PCWSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);
BOOL WINAPI lib_win32_file_test_info(HANDLE,LPBY_HANDLE_FILE_INFORMATION);
DWORD WINAPI lib_win32_file_test_final(HANDLE,PWSTR,DWORD,DWORD);
BOOL WINAPI lib_win32_file_test_close(HANDLE);
#define CreateFileW lib_win32_file_test_open
#define GetFileInformationByHandle lib_win32_file_test_info
#define GetFinalPathNameByHandleW lib_win32_file_test_final
#define CloseHandle lib_win32_file_test_close
