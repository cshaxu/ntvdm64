#include <nt.h>
#include <ntrtl.h>
#include <nturtl.h>
#include <windows.h>
#include <oemuni.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#define UNIT_FS_DECLARATIONS_ONLY
#include "../../support/unit/mock_fs.h"
#include "compat/include/guest_oem_bindings.h"
#include "compat/include/guest_drive_bindings.h"

/* Test-only CP932 boundary: never changes the host/system code page. */
static const WCHAR mvdm_host_oemuni_test_full_path[] = L"C:\\\x8868\\x.txt";
static int mvdm_host_oemuni_test_path_mode;
static int mvdm_host_oemuni_test_mapped_search;
static NTSTATUS mvdm_host_oemuni_test_conversion_status;
static ULONG NTAPI mvdm_host_oemuni_test_fixed_path(PCWSTR input, ULONG bytes, PWSTR output, PWSTR *part)
{
    ULONG size = sizeof(mvdm_host_oemuni_test_full_path);
    (void)input;
    if (mvdm_host_oemuni_test_path_mode == 4 && bytes) return size + sizeof(WCHAR);
    if (mvdm_host_oemuni_test_path_mode == 5 && bytes) { SetLastError(ERROR_NOT_READY); return 0; }
    if (mvdm_host_oemuni_test_path_mode == 6) return 32768 * sizeof(WCHAR);
    if (mvdm_host_oemuni_test_path_mode == 9) {
        if (bytes < MAX_PATH * sizeof(WCHAR)) return MAX_PATH * sizeof(WCHAR);
        for (ULONG i = 0; i < MAX_PATH - 1; ++i) output[i] = 0x8868;
        output[MAX_PATH - 1] = 0;
        return (MAX_PATH - 1) * sizeof(WCHAR);
    }
    if (mvdm_host_oemuni_test_path_mode == 8) return MAX_PATH * sizeof(WCHAR);
    if (mvdm_host_oemuni_test_path_mode == 1) return 0;
    if (mvdm_host_oemuni_test_path_mode == 2) return (MAX_PATH + 1) * sizeof(WCHAR);
    if (bytes < size) return size;
    memcpy(output, mvdm_host_oemuni_test_full_path, size);
    if (part) *part = mvdm_host_oemuni_test_path_mode == 3 ? NULL : output + 5;
    return size - sizeof(WCHAR);
}

static NTSTATUS NTAPI mvdm_host_oemuni_test_cp932_oem(POEM_STRING dst, PUNICODE_STRING src, BOOLEAN allocate)
{
    if (mvdm_host_oemuni_test_conversion_status) return mvdm_host_oemuni_test_conversion_status;
    int size = WideCharToMultiByte(932, 0, src->Buffer, src->Length / 2,
        NULL, 0, NULL, NULL);
    if (!size) return (NTSTATUS)0xc000000d;
    if (allocate) {
        dst->Buffer = RtlAllocateHeap(RtlProcessHeap(), 0, size + 1);
        if (!dst->Buffer) return (NTSTATUS)0xc0000017;
        dst->MaximumLength = (USHORT)(size + 1);
    }
    if (dst->MaximumLength <= size) return (NTSTATUS)0x80000005;
    WideCharToMultiByte(932, 0, src->Buffer, src->Length / 2,
        dst->Buffer, size, NULL, NULL);
    dst->Buffer[size] = 0;
    dst->Length = (USHORT)size;
    return 0;
}

static int mvdm_host_oemuni_test_single_byte_size;
static ULONG NTAPI mvdm_host_oemuni_test_cp932_size(PCUNICODE_STRING src)
{
    if (mvdm_host_oemuni_test_single_byte_size) return src->Length / sizeof(WCHAR) + 1;
    if (!src->Length) return 1;
    return WideCharToMultiByte(932, 0, src->Buffer, src->Length / 2,
        NULL, 0, NULL, NULL) + 1;
}

static ULONG NTAPI mvdm_host_oemuni_test_fixed_current(ULONG bytes, PWSTR output)
{
    if (mvdm_host_oemuni_test_path_mode == 10 || mvdm_host_oemuni_test_path_mode == 11) {
        /* 259 or 260 OEM bytes plus NUL in WOW's MAX_PATH destination. */
        unsigned n = mvdm_host_oemuni_test_path_mode == 10 ? 131 : 132;
        if (bytes < (n + 1) * sizeof(WCHAR)) return (n + 1) * sizeof(WCHAR);
        memcpy(output, L"C:\\", 3 * sizeof(WCHAR));
        for (unsigned i = 3; i < 131; ++i) output[i] = 0x8868;
        if (n == 132) output[131] = L'A';
        output[n] = 0;
        return n * sizeof(WCHAR);
    }
    return mvdm_host_oemuni_test_fixed_path(L"", bytes, output, NULL);
}

static DWORD WINAPI mvdm_host_oemuni_test_fixed_search(LPCWSTR path, LPCWSTR name, LPCWSTR extension,
    DWORD chars, LPWSTR output, LPWSTR *part)
{
    if(mvdm_host_oemuni_test_mapped_search)return compat_guest_fs_search_path_w(path,name,extension,chars,output,part);
    (void)path; (void)name; (void)extension;
    return mvdm_host_oemuni_test_fixed_path(L"", chars * sizeof(WCHAR), output, part) / sizeof(WCHAR);
}

static DWORD WINAPI mvdm_host_oemuni_test_fixed_short(LPCWSTR input, LPWSTR output, DWORD chars)
{
    return mvdm_host_oemuni_test_fixed_path(input, chars*sizeof(WCHAR), output, NULL)/sizeof(WCHAR);
}
static WCHAR mvdm_host_oemuni_test_computer_tail;
static BOOL WINAPI mvdm_host_oemuni_test_fixed_computer(LPWSTR output, LPDWORD chars)
{
    if (*chars != 16 || !mvdm_host_oemuni_test_computer_tail) { SetLastError(ERROR_INVALID_DATA); return FALSE; }
    for (unsigned i = 0; i < 7; ++i) output[i] = 0x8868;
    output[7] = mvdm_host_oemuni_test_computer_tail; output[8] = 0; *chars = 8; return TRUE;
}

static int mvdm_host_oemuni_test_volume_failure, mvdm_host_oemuni_test_outstanding, mvdm_host_oemuni_test_fail_allocation, mvdm_host_oemuni_test_environment_mode;
static DWORD WINAPI mvdm_host_oemuni_test_checked_environment(LPCSTR name, LPSTR output, DWORD capacity)
{
    if (mvdm_host_oemuni_test_environment_mode == 1 && capacity) return capacity + 1;
    if (mvdm_host_oemuni_test_environment_mode == 2 && capacity) { SetLastError(ERROR_ENVVAR_NOT_FOUND); return 0; }
    if (mvdm_host_oemuni_test_environment_mode == 3) return 65536;
    return GetEnvironmentVariableA(name, output, capacity);
}
static PVOID NTAPI mvdm_host_oemuni_test_counted_alloc(PVOID heap, ULONG flags, SIZE_T size)
{
    PVOID p;
    if (mvdm_host_oemuni_test_fail_allocation) return NULL;
    p = RtlAllocateHeap(heap, flags, size);
    if (p) ++mvdm_host_oemuni_test_outstanding;
    return p;
}
static BOOLEAN NTAPI mvdm_host_oemuni_test_counted_free(PVOID heap, ULONG flags, PVOID p)
{
    BOOLEAN result = RtlFreeHeap(heap, flags, p);
    if (p && result) --mvdm_host_oemuni_test_outstanding;
    return result;
}
static BOOL WINAPI mvdm_host_oemuni_test_fixed_volume(LPCWSTR root, LPWSTR volume, DWORD volume_size,
    LPDWORD serial, LPDWORD component, LPDWORD flags, LPWSTR fs, DWORD fs_size)
{
    (void)root; (void)serial; (void)component; (void)flags;
    if (mvdm_host_oemuni_test_volume_failure) { SetLastError(ERROR_NOT_READY); return FALSE; }
    if ((volume && volume_size < 2) || (fs && fs_size < 2)) {
        SetLastError(ERROR_MORE_DATA); return FALSE;
    }
    if (volume) { volume[0] = 0x8868; volume[1] = 0; }
    if (fs) { fs[0] = 0x8868; fs[1] = 0; }
    return TRUE;
}

#define RtlGetFullPathName_U mvdm_host_oemuni_test_fixed_path
#define RtlUnicodeStringToOemString mvdm_host_oemuni_test_cp932_oem
#define RtlUnicodeStringToOemSize mvdm_host_oemuni_test_cp932_size
#define RtlGetCurrentDirectory_U mvdm_host_oemuni_test_fixed_current
#undef SearchPathW
#define SearchPathW mvdm_host_oemuni_test_fixed_search
#undef GetShortPathNameW
#define GetShortPathNameW mvdm_host_oemuni_test_fixed_short
#define GetComputerNameW mvdm_host_oemuni_test_fixed_computer
#undef GetVolumeInformationW
#define GetVolumeInformationW mvdm_host_oemuni_test_fixed_volume
#undef GetEnvironmentVariableA
#define GetEnvironmentVariableA mvdm_host_oemuni_test_checked_environment
#define RtlAllocateHeap mvdm_host_oemuni_test_counted_alloc
#define RtlFreeHeap mvdm_host_oemuni_test_counted_free
#include "../../../src/mvdm-host/oemuni/file.c"
#include "../../../src/mvdm-host/oemuni/process.c"

/* The original OEM wrapper now reaches the real mapped search core. Only the
 * output codec is CP932-substituted; this is not a native CP932-host claim. */
static int mvdm_host_oemuni_test_mapped_search_case(void)
{
    WCHAR cwd[2048],backing[2048],ini[2048];
    CHAR output[64],expected[64],*part;DWORD n,cap;int result=40;
    compat_guest_fs_drives *context=NULL;HANDLE file=INVALID_HANDLE_VALUE;
    if(!GetCurrentDirectoryW(2048,cwd))goto done;
    swprintf_s(backing,2048,L"%ls\\search-backing",cwd);
    swprintf_s(ini,2048,L"%ls\\search.ini",cwd);
    if(!unit_directory(backing,NULL) || !unit_profile(L"Drives",L"C",backing,ini))goto done;
    if(compat_guest_fs_drives_open(ini,&context))goto done;
    compat_guest_fs_bind(context);
    if(!compat_guest_fs_create_directory_w(L"C:\\\x8868",NULL))goto done;
    file=compat_guest_fs_open_w(mvdm_host_oemuni_test_full_path,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    if(file==INVALID_HANDLE_VALUE)goto done;
    unit_close(file);file=INVALID_HANDLE_VALUE;
    if(!compat_guest_fs_set_current_directory_w(L"C:\\\x8868"))goto done;
    mvdm_host_oemuni_test_mapped_search=1;
    n=(DWORD)WideCharToMultiByte(932,0,mvdm_host_oemuni_test_full_path,-1,expected,64,NULL,NULL);
    if(n!=12)goto done;
    for(cap=0;cap<=13;++cap){
        DWORD actual;
        memset(output,0x5a,sizeof(output));part=NULL;
        actual=SearchPathOem(NULL,"x.txt",NULL,cap,cap?output:NULL,&part);
        if(actual!=(cap<n?n:n-1) || mvdm_host_oemuni_test_outstanding)goto done;
        if(cap<n){if(output[0]!=0x5a)goto done;}
        else if(memcmp(output,expected,n) || part!=output+6 || strcmp(part,"x.txt") || output[n]!=0x5a)goto done;
    }
    if(SearchPathOem("C:\\Windows","win.ini",NULL,64,output,NULL) || mvdm_host_oemuni_test_outstanding)goto done;
    puts("MAPPED_SEARCH_CP932_OUTPUT_REAL_CORE_CAPACITY_FILEPART_HOST_MASK_PASS");result=0;
done:
    mvdm_host_oemuni_test_mapped_search=0;compat_guest_fs_bind(NULL);
    if(file!=INVALID_HANDLE_VALUE)unit_close(file);
    compat_guest_fs_drives_close(context);return result;
}

int main(void)
{
    CHAR output[65536], expected[64], *part = NULL;
    DWORD actual;
    int size = WideCharToMultiByte(932, 0, mvdm_host_oemuni_test_full_path, -1,
        expected, sizeof(expected), NULL, NULL);
    if (size != 12) return 2;
    memset(output, 0x5a, sizeof(output));
    actual = GetFullPathNameOem("x.txt", sizeof(output), output, &part);
    printf("S37_DBCS_FULLPATH actual_length=%lu expected_length=%d part=%ld expected_part=6 terminator=%u\n",
        actual, size - 1, part ? (long)(part - output) : -1,
        (unsigned char)output[size-1]);
    if (actual != 11 || part != output + 6 ||
        memcmp(output, expected, size)) return 3;
    memset(output, 0x5a, sizeof(output));
    actual = GetFullPathNameOem("x.txt", 11, output, NULL);
    if (actual != 12 || output[0] != 0x5a || output[11] != 0x5a) return 4;
    actual = GetFullPathNameOem("x.txt", 12, output, NULL);
    if (actual != 11 || memcmp(output, expected, size) || output[12] != 0x5a) return 5;
    for (mvdm_host_oemuni_test_path_mode = 1; mvdm_host_oemuni_test_path_mode <= 2; ++mvdm_host_oemuni_test_path_mode) {
        memset(output, 0x5a, sizeof(output));
        if (GetFullPathNameOem("x.txt", sizeof(output), output, NULL) ||
            output[0] != 0x5a) return 6;
    }
    mvdm_host_oemuni_test_path_mode = 9;
    memset(output, 0x5a, sizeof(output));
    actual = 2 * (MAX_PATH - 1);
    if (GetFullPathNameOem("x.txt", actual, output, NULL) != actual + 1 ||
        output[0] != 0x5a || mvdm_host_oemuni_test_outstanding) return 51;
    if (GetFullPathNameOem("x.txt", actual + 1, output, NULL) != actual ||
        output[actual] || output[actual + 1] != 0x5a || mvdm_host_oemuni_test_outstanding) return 52;
    mvdm_host_oemuni_test_path_mode = 8;
    output[0] = 0x5a;
    if (GetFullPathNameOem("x.txt", sizeof(output), output, NULL) ||
        output[0] != 0x5a || mvdm_host_oemuni_test_outstanding) return 53;
    mvdm_host_oemuni_test_path_mode = 3;
    part = output;
    if (GetFullPathNameOem("x.txt", sizeof(output), output, &part) != 11 || part) return 7;
    puts("S37_DBCS_FULLPATH_LENGTH_COPY_FILEPART_SHORT_EXACT_BUFFER_OK");
    mvdm_host_oemuni_test_path_mode = 0;
    memset(output, 0x5a, sizeof(output));
    actual = GetCurrentDirectoryOem(11, output);
    if (actual != 12 || output[0] != 0x5a || output[11] != 0x5a) return 8;
    if (GetCurrentDirectoryOem(12, output) != 11 || memcmp(output, expected, 12)) return 13;
    memset(output, 0x5a, sizeof(output));
    actual = SearchPathOem(NULL, "x.txt", NULL, 11, output, &part);
    if (actual != 12 || output[0] != 0x5a || output[11] != 0x5a) return 9;
    if (SearchPathOem(NULL, "x.txt", NULL, 12, output, &part) != 11 ||
        part != output+6 || memcmp(output, expected, 12)) return 14;
    memset(output, 0x5a, sizeof(output));
    part = output + 1;
    if (SearchPathOem(".", "x", ".txt", 11, output, &part) != 12 ||
        output[0] != 0x5a || part != output + 1 || mvdm_host_oemuni_test_outstanding) return 41;
    puts("S37_DBCS_CURRENT_SEARCH_CAPACITY_OK");
    {
        CHAR volume[8], fs[8];
        int which;
        for (which = 0; which < 2; ++which) {
            memset(volume, 0x5a, sizeof(volume));
            memset(fs, 0x5a, sizeof(fs));
            SetLastError(0);
            actual = GetVolumeInformationOem("C:\\", volume, which ? 3 : 2,
                NULL, NULL, NULL, fs, which ? 2 : 3);
            printf("S37_VOLUME_BOUNDARY side=%d result=%lu error=%lu canary=%u outstanding=%d\n",
                which, actual, GetLastError(), (unsigned char)(which ? fs[2] : volume[2]), mvdm_host_oemuni_test_outstanding);
            if (actual || GetLastError() != ERROR_MORE_DATA ||
                (which ? fs[2] : volume[2]) != 0x5a || mvdm_host_oemuni_test_outstanding) return 18;
        }
        if (!GetVolumeInformationOem("C:\\", volume, 3, NULL, NULL, NULL, fs, 3) ||
            (unsigned char)volume[0] != 0x95 || (unsigned char)volume[1] != 0x5c ||
            volume[2] || memcmp(volume, fs, 3) || mvdm_host_oemuni_test_outstanding) return 19;
        if (!GetVolumeInformationOem("C:\\", NULL, 0, NULL, NULL, NULL, NULL, 0) || mvdm_host_oemuni_test_outstanding) return 20;
        mvdm_host_oemuni_test_volume_failure = 1;
        if (GetVolumeInformationOem("C:\\", volume, 3, NULL, NULL, NULL, fs, 3) ||
            GetLastError() != ERROR_NOT_READY || mvdm_host_oemuni_test_outstanding) return 21;
    }
    puts("S37_DBCS_VOLUME_BOTH_CAPACITIES_OPTIONAL_FAILURE_CLEANUP_OK");
    {
        /* Force the single-byte sizing path with a CP932 converter. Each
         * destination has room for a sentinel beyond the declared capacity. */
        mvdm_host_oemuni_test_single_byte_size = 1;
        mvdm_host_oemuni_test_path_mode = 11;
        memset(output, 0x5a, sizeof(output));
        if (GetCurrentDirectoryOem(MAX_PATH, output) || output[MAX_PATH] != 0x5a) return 62;
        mvdm_host_oemuni_test_path_mode = 0;
        if (SearchPathOem(NULL, "x.txt", NULL, 11, output, NULL) || output[11] != 0x5a) return 63;
        if (GetShortPathNameOem("x.txt", output, 11) || output[11] != 0x5a) return 64;
        if (GetShortPathNameOem("x.txt", output, 12) != 11 || memcmp(output,expected,12)) return 66;
        mvdm_host_oemuni_test_single_byte_size = 0;
        static const DWORD capacities[] = {0, 1, 10, 11, 12, 65536};
        static const char *names[] = {"current", "search"};
        unsigned i, api, mismatches = 0;
        for (api = 0; api < 2; ++api) {
            for (i = 0; i < sizeof(capacities)/sizeof(capacities[0]); ++i) {
                DWORD cap = capacities[i], wanted = cap < 12 ? 12 : 11;
                int valid;
                memset(output, 0x5a, sizeof(output));
                SetLastError(0);
                switch (api) {
                case 0: actual = GetCurrentDirectoryOem(cap, output); break;
                default: actual = SearchPathOem(NULL, "x.txt", NULL, cap, output, NULL); break;
                }
                valid = actual == wanted && (cap < 12 ? output[0] == 0x5a :
                    memcmp(output, expected, 12) == 0);
                if (!valid) ++mismatches;
                printf("S37_SIZE_MATRIX api=%s cap=%lu actual=%lu expected=%lu error=%lu contract=%s\n",
                    names[api], cap, actual, wanted, GetLastError(), valid ? "PASS" : "FAIL");
            }
        }
        if (mismatches) return 22;
        mvdm_host_oemuni_test_path_mode = 10;
        memset(output, 0x5a, sizeof(output));
        if (GetCurrentDirectoryOem(MAX_PATH, output) != MAX_PATH - 1 ||
            output[MAX_PATH - 1] || output[MAX_PATH] != 0x5a) return 50;
        mvdm_host_oemuni_test_path_mode = 11;
        memset(output, 0x5a, sizeof(output));
        if (GetCurrentDirectoryOem(MAX_PATH, output) != MAX_PATH + 1 ||
            output[0] != 0x5a || output[MAX_PATH] != 0x5a) return 51;
        puts("S37_SIZE_MATRIX_ALL_12_PASS");
        for (mvdm_host_oemuni_test_path_mode = 4; mvdm_host_oemuni_test_path_mode <= 7; ++mvdm_host_oemuni_test_path_mode) {
            DWORD error = mvdm_host_oemuni_test_path_mode == 5 ? ERROR_NOT_READY :
                mvdm_host_oemuni_test_path_mode == 7 ? ERROR_NOT_ENOUGH_MEMORY : ERROR_MORE_DATA;
            mvdm_host_oemuni_test_fail_allocation = mvdm_host_oemuni_test_path_mode == 7;
            memset(output, 0x5a, sizeof(output));
            SetLastError(0);
            actual = SearchPathOem(NULL, "x.txt", NULL, 12, output, NULL);
            if (actual || GetLastError() != error || output[0] != 0x5a || mvdm_host_oemuni_test_outstanding) return 23;
        }
        for (mvdm_host_oemuni_test_path_mode = 4; mvdm_host_oemuni_test_path_mode <= 7; ++mvdm_host_oemuni_test_path_mode) {
            DWORD error = mvdm_host_oemuni_test_path_mode == 5 ? ERROR_NOT_READY :
                mvdm_host_oemuni_test_path_mode == 7 ? ERROR_NOT_ENOUGH_MEMORY : ERROR_MORE_DATA;
            mvdm_host_oemuni_test_fail_allocation = mvdm_host_oemuni_test_path_mode == 7;
            memset(output, 0x5a, sizeof(output));
            SetLastError(0);
            actual = GetShortPathNameOem("x.txt", output, 12);
            if (actual || GetLastError() != error || output[0] != 0x5a || mvdm_host_oemuni_test_outstanding) return 48;
        }
        puts("S37_QUERY_GROWTH_FAILURE_OVERSIZE_ALLOCATION_CLEANUP_OK");
        mvdm_host_oemuni_test_path_mode = 0;
        mvdm_host_oemuni_test_fail_allocation = 0;
        memset(output, 0x5a, sizeof(output));
        actual = GetShortPathNameOem("x.txt", output, 11);
        if (actual != 12 || output[0] != 0x5a || output[11] != 0x5a) return 24;
        for (i=0; i<sizeof(capacities)/sizeof(capacities[0]); ++i) {
            DWORD cap=capacities[i];
            memset(output,0x5a,sizeof(output));
            actual=GetShortPathNameOem("x.txt",output,cap);
            if (actual!=(cap<12 ? 12u:11u) || mvdm_host_oemuni_test_outstanding ||
                (cap<12 ? output[0]!=0x5a : memcmp(output,expected,12))) return 26;
        }
        if (GetShortPathNameOem("x.txt",NULL,0)!=12 || mvdm_host_oemuni_test_outstanding) return 27;
        mvdm_host_oemuni_test_conversion_status=STATUS_NO_MEMORY;
        if (GetShortPathNameOem("x.txt",output,12) || GetLastError()!=ERROR_NOT_ENOUGH_MEMORY || mvdm_host_oemuni_test_outstanding) return 28;
        mvdm_host_oemuni_test_conversion_status=0;
        memset(output, 0x5a, sizeof(output));
        /* demGetComputerName supplies 16 bytes. Seven CP932 pairs plus ASCII fit exactly. */
        actual = 16;
        mvdm_host_oemuni_test_computer_tail = L'A';
        if (!GetComputerNameOem(output, &actual) || actual != 15 || output[14] != 'A' ||
            output[15] || output[16] != 0x5a || mvdm_host_oemuni_test_outstanding) return 29;
        memset(output, 0x5a, sizeof(output));
        actual = 16;
        mvdm_host_oemuni_test_computer_tail = 0x8868;
        SetLastError(0);
        if (GetComputerNameOem(output, &actual) || actual != 17 || output[0] != 0x5a ||
            output[16] != 0x5a || GetLastError() != ERROR_BUFFER_OVERFLOW || mvdm_host_oemuni_test_outstanding) return 25;
        actual = 16;
        mvdm_host_oemuni_test_conversion_status = STATUS_NO_MEMORY;
        if (GetComputerNameOem(output, &actual) || actual != 17 || output[0] != 0x5a ||
            GetLastError() != ERROR_NOT_ENOUGH_MEMORY || mvdm_host_oemuni_test_outstanding) return 31;
        mvdm_host_oemuni_test_conversion_status = 0;
        actual = 16;
        mvdm_host_oemuni_test_computer_tail = 0;
        if (GetComputerNameOem(output, &actual) || output[0] != 0x5a ||
            GetLastError() != ERROR_INVALID_DATA || mvdm_host_oemuni_test_outstanding) return 30;
        mvdm_host_oemuni_test_fail_allocation = 1;
        if (GetComputerNameOem(output, &actual) || output[0] != 0x5a ||
            GetLastError() != ERROR_NOT_ENOUGH_MEMORY || mvdm_host_oemuni_test_outstanding) return 49;
        mvdm_host_oemuni_test_fail_allocation = 0;
        puts("S37_SHORTPATH_COMPUTER_CAPACITY_LENGTH_FAILURE_CLEANUP_OK");
    }
    {
        static const DWORD capacities[] = {0,1,2,3,65536};
        unsigned i;
        int failures = 0;
        if (GetACP() != 1252) return 32;
        if (!SetEnvironmentVariableW(L"S37_ENV_DBCS", L"\x00a7")) return 33;
        if (WideCharToMultiByte(932,0,L"\x00a7",-1,expected,sizeof(expected),NULL,NULL)!=3) return 34;
        for (i=0;i<sizeof(capacities)/sizeof(capacities[0]);++i) {
            DWORD cap=capacities[i], wanted=cap<3?3:2;
            memset(output,0x5a,sizeof(output));
            actual=GetEnvironmentVariableOem("S37_ENV_DBCS",cap?output:NULL,cap);
            if (actual!=wanted || (cap<3?output[0]!=0x5a:memcmp(output,expected,3)) || mvdm_host_oemuni_test_outstanding)
                ++failures;
            printf("S37_ENV_DBCS cap=%lu actual=%lu expected=%lu failures=%d\n",cap,actual,wanted,failures);
        }
        if (failures) return 36;
        mvdm_host_oemuni_test_single_byte_size = 1;
        memset(output, 0x5a, sizeof(output));
        if (GetEnvironmentVariableOem("S37_ENV_DBCS", output, 2) || output[2] != 0x5a ||
            output[0] != 0x5a || mvdm_host_oemuni_test_outstanding) return 65;
        mvdm_host_oemuni_test_single_byte_size = 0;
        memset(output, 0x5a, sizeof(output));
        if (ExpandEnvironmentStringsOem("%S37_ENV_DBCS%", output, 3) != 3 ||
            memcmp(output, expected, 3) || output[3] != 0x5a) return 43;
        if (!SetEnvironmentVariableW(L"S37_ENV_DBCS", L"")) return 44;
        SetLastError(ERROR_ACCESS_DENIED);
        output[0]=0x5a;
        if (GetEnvironmentVariableOem("S37_ENV_DBCS",output,3) || output[0] || mvdm_host_oemuni_test_outstanding) return 45;
        if (GetEnvironmentVariableOem("S37_ENV_DBCS",NULL,0) != 1 || mvdm_host_oemuni_test_outstanding) return 46;
        if (!SetEnvironmentVariableW(L"S37_ENV_DBCS", L"\x00a7")) return 47;
        puts("S37_ENV_ANSI_ONE_OEM_TWO_BYTE_CAPACITIES_OK");
        for (mvdm_host_oemuni_test_environment_mode=1;mvdm_host_oemuni_test_environment_mode<=4;++mvdm_host_oemuni_test_environment_mode) {
            DWORD error=mvdm_host_oemuni_test_environment_mode==2?ERROR_ENVVAR_NOT_FOUND:
                mvdm_host_oemuni_test_environment_mode==4?ERROR_NOT_ENOUGH_MEMORY:ERROR_MORE_DATA;
            mvdm_host_oemuni_test_fail_allocation=mvdm_host_oemuni_test_environment_mode==4;
            memset(output,0x5a,sizeof(output));
            SetLastError(0);
            actual=GetEnvironmentVariableOem("S37_ENV_DBCS",output,sizeof(output));
            if (actual || GetLastError()!=error || output[0]!=0x5a || mvdm_host_oemuni_test_outstanding) return 37;
        }
        mvdm_host_oemuni_test_fail_allocation=mvdm_host_oemuni_test_environment_mode=0;
        if (!SetEnvironmentVariableW(L"S37_ENV_DBCS",NULL)) return 35;
        puts("S37_ENV_GROWTH_REMOVAL_OVERSIZE_ALLOCATION_CLEANUP_OK");
    }
    return mvdm_host_oemuni_test_mapped_search_case();
}
