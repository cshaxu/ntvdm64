/*
 * Test-only host-medium contract for the original SoftPC nt_com.c body.
 *
 * This translation unit includes the selected mirror source unchanged and
 * substitutes only its Win32 serial-device calls.  It is not linked into a
 * product binary and is not a serial-device provider.  The fixture proves
 * that the original open/write/receive/read/close state machine accepts a
 * successful, CTS-capable host-medium contract when the current machine has
 * no physical or virtual paired serial endpoint.
 */

#include <windows.h>

#undef CreateFile
#undef CreateEvent
#define CreateFile mvdm_host_host_test_mock_create_file
#define CloseHandle mvdm_host_host_test_mock_close_handle
#define CreateEvent mvdm_host_host_test_mock_create_event
#define CreateThread mvdm_host_host_test_mock_create_thread
#define DeleteCriticalSection mvdm_host_host_test_mock_delete_critical_section
#define EnterCriticalSection mvdm_host_host_test_mock_enter_critical_section
#define InitializeCriticalSection mvdm_host_host_test_mock_initialize_critical_section
#define LeaveCriticalSection mvdm_host_host_test_mock_leave_critical_section
#define GetCommState mvdm_host_host_test_mock_get_comm_state
#define GetCommTimeouts mvdm_host_host_test_mock_get_comm_timeouts
#define GetLastError mvdm_host_host_test_mock_get_last_error
#define GetOverlappedResult mvdm_host_host_test_mock_get_overlapped_result
#define ReadFile mvdm_host_host_test_mock_read_file
#define SetCommState mvdm_host_host_test_mock_set_comm_state
#define SetCommTimeouts mvdm_host_host_test_mock_set_comm_timeouts
#define SetEvent mvdm_host_host_test_mock_set_event
#define SetupComm mvdm_host_host_test_mock_setup_comm
#define WaitForMultipleObjects mvdm_host_host_test_mock_wait_for_multiple_objects
#define WaitForSingleObject mvdm_host_host_test_mock_wait_for_single_object
#define WriteFile mvdm_host_host_test_mock_write_file
#define ClearCommError mvdm_host_host_test_mock_clear_comm_error

HANDLE WINAPI mvdm_host_host_test_mock_create_file(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES,
                              DWORD, DWORD, HANDLE);
BOOL WINAPI mvdm_host_host_test_mock_close_handle(HANDLE);
HANDLE WINAPI mvdm_host_host_test_mock_create_event(LPSECURITY_ATTRIBUTES, BOOL, BOOL, LPCSTR);
HANDLE WINAPI mvdm_host_host_test_mock_create_thread(LPSECURITY_ATTRIBUTES, SIZE_T,
                                DWORD (__cdecl *)(PVOID), LPVOID, DWORD, LPDWORD);
VOID WINAPI mvdm_host_host_test_mock_delete_critical_section(LPCRITICAL_SECTION);
VOID WINAPI mvdm_host_host_test_mock_enter_critical_section(LPCRITICAL_SECTION);
VOID WINAPI mvdm_host_host_test_mock_initialize_critical_section(LPCRITICAL_SECTION);
VOID WINAPI mvdm_host_host_test_mock_leave_critical_section(LPCRITICAL_SECTION);
BOOL WINAPI mvdm_host_host_test_mock_get_comm_state(HANDLE, LPDCB);
BOOL WINAPI mvdm_host_host_test_mock_get_comm_timeouts(HANDLE, LPCOMMTIMEOUTS);
DWORD WINAPI mvdm_host_host_test_mock_get_last_error(void);
BOOL WINAPI mvdm_host_host_test_mock_get_overlapped_result(HANDLE, LPOVERLAPPED, LPDWORD, BOOL);
BOOL WINAPI mvdm_host_host_test_mock_read_file(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
BOOL WINAPI mvdm_host_host_test_mock_set_comm_state(HANDLE, LPDCB);
BOOL WINAPI mvdm_host_host_test_mock_set_comm_timeouts(HANDLE, LPCOMMTIMEOUTS);
BOOL WINAPI mvdm_host_host_test_mock_set_event(HANDLE);
BOOL WINAPI mvdm_host_host_test_mock_setup_comm(HANDLE, DWORD, DWORD);
DWORD WINAPI mvdm_host_host_test_mock_wait_for_multiple_objects(DWORD, const HANDLE *, BOOL, DWORD);
DWORD WINAPI mvdm_host_host_test_mock_wait_for_single_object(HANDLE, DWORD);
BOOL WINAPI mvdm_host_host_test_mock_write_file(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);
BOOL WINAPI mvdm_host_host_test_mock_clear_comm_error(HANDLE, LPDWORD, LPCOMSTAT);

#include "mvdm-host/softpc.new/host/src/nt_com.c"

#include <stdio.h>
#include <string.h>

static DWORD mvdm_host_host_test_mock_last_error;
static unsigned char mvdm_host_host_test_mock_received_byte = 'R';
static unsigned char mvdm_host_host_test_mock_written_byte;
static int mvdm_host_host_test_mock_create_file_calls;
static int mvdm_host_host_test_mock_get_dcb_calls;
static int mvdm_host_host_test_mock_set_dcb_calls;
static int mvdm_host_host_test_mock_write_calls;
static int mvdm_host_host_test_mock_read_calls;
static int mvdm_host_host_test_mock_close_calls;

HANDLE WINAPI mvdm_host_host_test_mock_create_file(LPCSTR name, DWORD access, DWORD share,
                              LPSECURITY_ATTRIBUTES security,
                              DWORD disposition, DWORD flags,
                              HANDLE template_file)
{
    (void)access;
    (void)share;
    (void)security;
    (void)disposition;
    (void)flags;
    (void)template_file;
    if (strcmp(name, "MOCKCOM1") != 0) {
        mvdm_host_host_test_mock_last_error = ERROR_FILE_NOT_FOUND;
        return INVALID_HANDLE_VALUE;
    }
    ++mvdm_host_host_test_mock_create_file_calls;
    return (HANDLE)(ULONG_PTR)0x1001;
}

BOOL WINAPI mvdm_host_host_test_mock_close_handle(HANDLE handle)
{
    (void)handle;
    ++mvdm_host_host_test_mock_close_calls;
    return TRUE;
}

HANDLE WINAPI mvdm_host_host_test_mock_create_event(LPSECURITY_ATTRIBUTES security, BOOL manual,
                               BOOL initial, LPCSTR name)
{
    static ULONG_PTR next_handle = 0x2000;
    (void)security;
    (void)manual;
    (void)initial;
    (void)name;
    return (HANDLE)(next_handle++);
}

HANDLE WINAPI mvdm_host_host_test_mock_create_thread(LPSECURITY_ATTRIBUTES security,
                                SIZE_T stack_size,
                                DWORD (__cdecl *start)(PVOID),
                                LPVOID parameter, DWORD flags,
                                LPDWORD thread_id)
{
    (void)security;
    (void)stack_size;
    (void)start;
    (void)parameter;
    (void)flags;
    if (thread_id != NULL)
        *thread_id = 1;
    /* Close waits on this synthetic already-complete thread handle. */
    return (HANDLE)(ULONG_PTR)0x3001;
}

BOOL WINAPI mvdm_host_host_test_mock_get_comm_state(HANDLE handle, LPDCB dcb)
{
    (void)handle;
    ++mvdm_host_host_test_mock_get_dcb_calls;
    memset(dcb, 0, sizeof(*dcb));
    dcb->DCBlength = sizeof(*dcb);
    dcb->BaudRate = CBR_9600;
    dcb->ByteSize = 8;
    dcb->Parity = NOPARITY;
    dcb->StopBits = ONESTOPBIT;
    return TRUE;
}

BOOL WINAPI mvdm_host_host_test_mock_set_comm_state(HANDLE handle, LPDCB dcb)
{
    (void)handle;
    (void)dcb;
    ++mvdm_host_host_test_mock_set_dcb_calls;
    return TRUE;
}

BOOL WINAPI mvdm_host_host_test_mock_setup_comm(HANDLE handle, DWORD in_queue, DWORD out_queue)
{
    (void)handle;
    (void)in_queue;
    (void)out_queue;
    return TRUE;
}

BOOL WINAPI mvdm_host_host_test_mock_get_comm_timeouts(HANDLE handle, LPCOMMTIMEOUTS timeouts)
{
    (void)handle;
    memset(timeouts, 0, sizeof(*timeouts));
    return TRUE;
}

BOOL WINAPI mvdm_host_host_test_mock_set_comm_timeouts(HANDLE handle, LPCOMMTIMEOUTS timeouts)
{
    (void)handle;
    (void)timeouts;
    return TRUE;
}

BOOL WINAPI mvdm_host_host_test_mock_read_file(HANDLE handle, LPVOID buffer, DWORD requested,
                          LPDWORD received, LPOVERLAPPED overlapped)
{
    (void)handle;
    (void)overlapped;
    ++mvdm_host_host_test_mock_read_calls;
    if (requested == 0) {
        *received = 0;
        return TRUE;
    }
    ((unsigned char *)buffer)[0] = mvdm_host_host_test_mock_received_byte;
    *received = 1;
    return TRUE;
}

BOOL WINAPI mvdm_host_host_test_mock_write_file(HANDLE handle, LPCVOID buffer, DWORD requested,
                           LPDWORD written, LPOVERLAPPED overlapped)
{
    (void)handle;
    (void)overlapped;
    ++mvdm_host_host_test_mock_write_calls;
    if (requested != 1) {
        mvdm_host_host_test_mock_last_error = ERROR_INVALID_PARAMETER;
        return FALSE;
    }
    mvdm_host_host_test_mock_written_byte = ((const unsigned char *)buffer)[0];
    *written = 1;
    return TRUE;
}

DWORD WINAPI mvdm_host_host_test_mock_get_last_error(void)
{
    return mvdm_host_host_test_mock_last_error;
}

BOOL WINAPI mvdm_host_host_test_mock_get_overlapped_result(HANDLE handle, LPOVERLAPPED overlapped,
                                     LPDWORD transferred, BOOL wait)
{
    (void)handle;
    (void)overlapped;
    (void)wait;
    *transferred = 1;
    return TRUE;
}

BOOL WINAPI mvdm_host_host_test_mock_clear_comm_error(HANDLE handle, LPDWORD errors,
                                LPCOMSTAT stat)
{
    (void)handle;
    (void)stat;
    if (errors != NULL)
        *errors = 0;
    return TRUE;
}

BOOL WINAPI mvdm_host_host_test_mock_set_event(HANDLE event)
{
    (void)event;
    return TRUE;
}

DWORD WINAPI mvdm_host_host_test_mock_wait_for_multiple_objects(DWORD count, const HANDLE *handles,
                                         BOOL wait_all, DWORD timeout)
{
    (void)count;
    (void)handles;
    (void)wait_all;
    (void)timeout;
    return WAIT_OBJECT_0;
}

DWORD WINAPI mvdm_host_host_test_mock_wait_for_single_object(HANDLE handle, DWORD timeout)
{
    (void)handle;
    (void)timeout;
    return WAIT_OBJECT_0;
}

VOID WINAPI mvdm_host_host_test_mock_initialize_critical_section(LPCRITICAL_SECTION section)
{
    memset(section, 0, sizeof(*section));
}

VOID WINAPI mvdm_host_host_test_mock_delete_critical_section(LPCRITICAL_SECTION section)
{
    (void)section;
}

VOID WINAPI mvdm_host_host_test_mock_enter_critical_section(LPCRITICAL_SECTION section)
{
    (void)section;
}

VOID WINAPI mvdm_host_host_test_mock_leave_critical_section(LPCRITICAL_SECTION section)
{
    (void)section;
}

void *config_inquire(UTINY host_id, ConfigValues *values)
{
    static CHAR port_name[] = "MOCKCOM1";
    if (values != NULL) {
        memset(values, 0, sizeof(*values));
        strcpy(values->string, port_name);
        values->index = 1;
    }
    if (host_id == C_COM_SYNCWRITE || host_id == C_COM_TXBUFFER_SIZE)
        return NULL;
    return port_name;
}

BOOL SyncLineSettings(HANDLE file_handle, DCB *dcb,
                      DIVISOR_LATCH *divisor, LINE_CONTROL_REG *line)
{
    (void)file_handle;
    (void)dcb;
    memset(divisor, 0, sizeof(*divisor));
    memset(line, 0, sizeof(*line));
    return TRUE;
}

void SyncBaseLineSettings(int adapter, DIVISOR_LATCH *divisor,
                          LINE_CONTROL_REG *line)
{
    (void)adapter;
    (void)divisor;
    (void)line;
}

BOOL EnableMSRLSRRXmode(HANDLE file_handle, HANDLE event, unsigned char escape)
{
    (void)file_handle;
    (void)event;
    (void)escape;
    return TRUE;
}

void setup_RTSDTR(int adapter)
{
    (void)adapter;
}

void com_int_data(int adapter, int *controller, int *line)
{
    (void)adapter;
    *controller = 0;
    *line = 0;
}

void com_init(int adapter)
{
    (void)adapter;
}

void HostIdleNoActivity(void)
{
}

void tx_holding_register_empty(int adapter)
{
    (void)adapter;
}

void tx_shift_register_empty(int adapter)
{
    (void)adapter;
}

/* Unreached original branches remain in this direct-source fixture object.
 * Keep their surrounding SoftPC callbacks inert; the asserted route below
 * is open/write/GetCharsFromDriver/read/close only. */
void com_recv_char(int adapter) { (void)adapter; }
void com_modem_change(int adapter) { (void)adapter; }
void com_lsr_change(int adapter) { (void)adapter; }
SHORT host_error(int error_num, int options, char *extra)
{
    (void)error_num;
    (void)options;
    (void)extra;
    return 0;
}
VOID RcErrorBoxPrintf(UINT id, CHAR *message)
{
    (void)id;
    (void)message;
}
void ica_inb(io_addr port, IU8 *value)
{
    (void)port;
    *value = 0;
}
void ica_outb(io_addr port, IU8 value)
{
    (void)port;
    (void)value;
}
void *AddNewIOStatusBlockToList(void **first, void **last, void *value)
{
    (void)first;
    (void)last;
    return value;
}
int RemoveCompletedIOCTLs(void **first, void **last)
{
    (void)first;
    (void)last;
    return 0;
}
void *AllocStatusElement(void) { return NULL; }
int SendXOFFIoctl(HANDLE file, HANDLE event, int timeout, int count,
                  int xoff, void *status)
{
    (void)file;
    (void)event;
    (void)timeout;
    (void)count;
    (void)xoff;
    (void)status;
    return 0;
}
int FastSetCommMask(HANDLE file, HANDLE event, ULONG mask)
{
    (void)file;
    (void)event;
    (void)mask;
    return 1;
}
int FastGetCommModemStatus(HANDLE file, HANDLE event, PULONG status)
{
    (void)file;
    (void)event;
    *status = MS_CTS_ON;
    return 1;
}
BOOL FastWaitCommsOrCpuEvent(HANDLE file, PHANDLE events, int index,
                             PULONG mask, PULONG signalled)
{
    (void)file;
    (void)events;
    (void)index;
    *mask = 0;
    *signalled = 1;
    return TRUE;
}
BOOL FastCommSetBaudRate(HANDLE file, int baud)
{
    (void)file;
    (void)baud;
    return TRUE;
}
BOOL FastCommSetLineControl(HANDLE file, UCHAR stop, UCHAR parity, UCHAR bits)
{
    (void)file;
    (void)stop;
    (void)parity;
    (void)bits;
    return TRUE;
}
BOOL FastCommGetLineControl(HANDLE file, UCHAR *stop, UCHAR *parity, UCHAR *bits)
{
    (void)file;
    *stop = ONESTOPBIT;
    *parity = NOPARITY;
    *bits = 8;
    return TRUE;
}
LONG VdmUnhandledExceptionFilter(struct _EXCEPTION_POINTERS *exception)
{
    (void)exception;
    return EXCEPTION_EXECUTE_HANDLER;
}
int DisplayErrorTerm(int error, DWORD os_error, char *file, int line)
{
    (void)error;
    (void)os_error;
    (void)file;
    (void)line;
    return 0;
}

int main(void)
{
    UTINY data = 0;
    int error = 0;

    if (!host_com_open(0)) {
        fprintf(stderr, "open failed\n");
        return 1;
    }
    host_com_write(0, 'T');
    if (mvdm_host_host_test_mock_write_calls != 1 || mvdm_host_host_test_mock_written_byte != 'T') {
        fprintf(stderr, "write contract failed\n");
        return 2;
    }
    if (GetCharsFromDriver(0) != 1) {
        fprintf(stderr, "receive injection failed\n");
        return 3;
    }
    host_com_read(0, &data, &error);
    if (data != 'R' || error != 0) {
        fprintf(stderr, "read contract failed: data=%u error=%d\n", data, error);
        return 4;
    }
    host_com_close(0);
    if (mvdm_host_host_test_mock_create_file_calls != 1 || mvdm_host_host_test_mock_get_dcb_calls != 1 ||
        mvdm_host_host_test_mock_set_dcb_calls < 2 || mvdm_host_host_test_mock_read_calls == 0 || mvdm_host_host_test_mock_close_calls < 1) {
        fprintf(stderr, "lifecycle accounting failed\n");
        return 5;
    }
    puts("T420_S30_NT_COM_MOCK_OPEN_WRITE_READ_CLOSE_OK");
    return 0;
}
