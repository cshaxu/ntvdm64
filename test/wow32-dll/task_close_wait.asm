; Test-only SDK binding. Observe completion after the real wait closes.
.386
.model flat
extern _wow32_dll_test_task_close_wait@4:proc
.const
public __imp__CloseThreadpoolWait@4
__imp__CloseThreadpoolWait@4 dd _wow32_dll_test_task_close_wait@4
end
