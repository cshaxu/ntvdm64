set(source "${NTVDM_REPO}/src/mvdm-host/wow32/wuclip.c")
set(selected)
foreach(name IN ITEMS WU32NativeClipboardWindow WU32ChangeClipboardChain WU32OpenClipboard WU32CloseClipboard WU32GetClipboardOwner WU32GetClipboardViewer WU32SetClipboardViewer)
  ntvdm_function_body(body "${source}" "${name}")
  string(APPEND selected "${body}\n")
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/selected-clipboard-open-close.inc" CONTENT "${selected}" @ONLY)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/clipboard-api-binding.h" CONTENT [=[#include <windows.h>
DWORD WINAPI epoch_sequence(void);
HWND WINAPI epoch_owner(void);
DWORD WINAPI epoch_owner_pid(HWND, LPDWORD);
DWORD WINAPI epoch_current_pid(void);
#define GetClipboardSequenceNumber epoch_sequence
#define GetClipboardOwner epoch_owner
#define GetWindowThreadProcessId epoch_owner_pid
#define GetCurrentProcessId epoch_current_pid
]=] @ONLY)
fixture(clipboard-epoch CL test/mvdm-host/wow32/clipboard_epoch_test.c
  src/compat/wow/wow_clipboard_epoch.c)
set_property(TARGET clipboard-epoch_objects PROPERTY COMPILE_OPTIONS /nologo /W4 /WX
  "/FI${CMAKE_BINARY_DIR}/clipboard-api-binding.h")
target_include_directories(clipboard-epoch_objects PRIVATE "${CMAKE_BINARY_DIR}")
