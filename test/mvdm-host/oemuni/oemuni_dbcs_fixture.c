#include <nt.h>
#include <ntrtl.h>
#include <nturtl.h>
#include <windows.h>
#include <oemuni.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "compat/include/guest_oem_bindings.h"
#include "compat/include/guest_drive_bindings.h"

/* Test-only CP932 boundary: never changes the host/system code page. */
static const WCHAR full_path[] = L"C:\\\x8868\\x.txt";
static int path_mode;
static int mapped_search;
static NTSTATUS conversion_status;
static ULONG NTAPI fixed_path(PCWSTR input, ULONG bytes, PWSTR output, PWSTR *part)
{
    ULONG size = sizeof(full_path);
    (void)input;
    if (path_mode == 4 && bytes) return size + sizeof(WCHAR);
    if (path_mode == 5 && bytes) { SetLastError(ERROR_NOT_READY); return 0; }
    if (path_mode == 6) return 32768 * sizeof(WCHAR);
    if (path_mode == 9) {
        if (bytes < MAX_PATH * sizeof(WCHAR)) return MAX_PATH * sizeof(WCHAR);
        for (ULONG i = 0; i < MAX_PATH - 1; ++i) output[i] = 0x8868;
        output[MAX_PATH - 1] = 0;
        return (MAX_PATH - 1) * sizeof(WCHAR);
    }
    if (path_mode == 8) return MAX_PATH * sizeof(WCHAR);
    if (path_mode == 1) return 0;
    if (path_mode == 2) return (MAX_PATH + 1) * sizeof(WCHAR);
    if (bytes < size) return size;
    memcpy(output, full_path, size);
    if (part) *part = path_mode == 3 ? NULL : output + 5;
    return size - sizeof(WCHAR);
}

static NTSTATUS NTAPI cp932_oem(POEM_STRING dst, PUNICODE_STRING src, BOOLEAN allocate)
{
    if (conversion_status) return conversion_status;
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

static int single_byte_size;
static ULONG NTAPI cp932_size(PCUNICODE_STRING src)
{
    if (single_byte_size) return src->Length / sizeof(WCHAR) + 1;
    if (!src->Length) return 1;
    return WideCharToMultiByte(932, 0, src->Buffer, src->Length / 2,
        NULL, 0, NULL, NULL) + 1;
}

static ULONG NTAPI fixed_current(ULONG bytes, PWSTR output)
{
    if (path_mode == 10 || path_mode == 11) {
        /* 259 or 260 OEM bytes plus NUL in WOW's MAX_PATH destination. */
        unsigned n = path_mode == 10 ? 131 : 132;
        if (bytes < (n + 1) * sizeof(WCHAR)) return (n + 1) * sizeof(WCHAR);
        memcpy(output, L"C:\\", 3 * sizeof(WCHAR));
        for (unsigned i = 3; i < 131; ++i) output[i] = 0x8868;
        if (n == 132) output[131] = L'A';
        output[n] = 0;
        return n * sizeof(WCHAR);
    }
    return fixed_path(L"", bytes, output, NULL);
}

static DWORD WINAPI fixed_search(LPCWSTR path, LPCWSTR name, LPCWSTR extension,
    DWORD chars, LPWSTR output, LPWSTR *part)
{
    if(mapped_search)return compat_fs_SearchPathW(path,name,extension,chars,output,part);
    (void)path; (void)name; (void)extension;
    return fixed_path(L"", chars * sizeof(WCHAR), output, part) / sizeof(WCHAR);
}

static DWORD WINAPI fixed_short(LPCWSTR input, LPWSTR output, DWORD chars)
{
    return fixed_path(input, chars*sizeof(WCHAR), output, NULL)/sizeof(WCHAR);
}
static WCHAR computer_tail;
static BOOL WINAPI fixed_computer(LPWSTR output, LPDWORD chars)
{
    if (*chars != 16 || !computer_tail) { SetLastError(ERROR_INVALID_DATA); return FALSE; }
    for (unsigned i = 0; i < 7; ++i) output[i] = 0x8868;
    output[7] = computer_tail; output[8] = 0; *chars = 8; return TRUE;
}

static int volume_failure, outstanding, fail_allocation, environment_mode;
static DWORD WINAPI checked_environment(LPCSTR name, LPSTR output, DWORD capacity)
{
    if (environment_mode == 1 && capacity) return capacity + 1;
    if (environment_mode == 2 && capacity) { SetLastError(ERROR_ENVVAR_NOT_FOUND); return 0; }
    if (environment_mode == 3) return 65536;
    return GetEnvironmentVariableA(name, output, capacity);
}
static PVOID NTAPI counted_alloc(PVOID heap, ULONG flags, SIZE_T size)
{
    PVOID p;
    if (fail_allocation) return NULL;
    p = RtlAllocateHeap(heap, flags, size);
    if (p) ++outstanding;
    return p;
}
static BOOLEAN NTAPI counted_free(PVOID heap, ULONG flags, PVOID p)
{
    BOOLEAN result = RtlFreeHeap(heap, flags, p);
    if (p && result) --outstanding;
    return result;
}
static BOOL WINAPI fixed_volume(LPCWSTR root, LPWSTR volume, DWORD volume_size,
    LPDWORD serial, LPDWORD component, LPDWORD flags, LPWSTR fs, DWORD fs_size)
{
    (void)root; (void)serial; (void)component; (void)flags;
    if (volume_failure) { SetLastError(ERROR_NOT_READY); return FALSE; }
    if ((volume && volume_size < 2) || (fs && fs_size < 2)) {
        SetLastError(ERROR_MORE_DATA); return FALSE;
    }
    if (volume) { volume[0] = 0x8868; volume[1] = 0; }
    if (fs) { fs[0] = 0x8868; fs[1] = 0; }
    return TRUE;
}

#define RtlGetFullPathName_U fixed_path
#define RtlUnicodeStringToOemString cp932_oem
#define RtlUnicodeStringToOemSize cp932_size
#define RtlGetCurrentDirectory_U fixed_current
#undef SearchPathW
#define SearchPathW fixed_search
#undef GetShortPathNameW
#define GetShortPathNameW fixed_short
#define GetComputerNameW fixed_computer
#undef GetVolumeInformationW
#define GetVolumeInformationW fixed_volume
#undef GetEnvironmentVariableA
#define GetEnvironmentVariableA checked_environment
#define RtlAllocateHeap counted_alloc
#define RtlFreeHeap counted_free
#include "../../../src/mvdm-host/oemuni/file.c"
#include "../../../src/mvdm-host/oemuni/process.c"

/* The original OEM wrapper now reaches the real mapped search core. Only the
 * output codec is CP932-substituted; this is not a native CP932-host claim. */
static int mapped_search_case(void)
{
    WCHAR cwd[2048],backing[2048],ini[2048];
    CHAR output[64],expected[64],*part;DWORD n,cap;int result=40;
    compat_guest_drives *context=NULL;HANDLE file=INVALID_HANDLE_VALUE;
    if(!GetCurrentDirectoryW(2048,cwd))goto done;
    swprintf_s(backing,2048,L"%ls\\search-backing",cwd);
    swprintf_s(ini,2048,L"%ls\\search.ini",cwd);
    if(!CreateDirectoryW(backing,NULL) || !WritePrivateProfileStringW(L"Drives",L"C",backing,ini))goto done;
    if(compat_guest_drives_open(ini,&context))goto done;
    if(!compat_guest_directory_create(context,L"C:\\\x8868",NULL))goto done;
    file=compat_guest_file_open(context,NULL,full_path,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL,FALSE);
    if(file==INVALID_HANDLE_VALUE)goto done;
    CloseHandle(file);file=INVALID_HANDLE_VALUE;
    if(compat_guest_drives_set_directory(context,L"C:\\\x8868"))goto done;
    compat_guest_fs_bind(context);mapped_search=1;
    n=(DWORD)WideCharToMultiByte(932,0,full_path,-1,expected,64,NULL,NULL);
    if(n!=12)goto done;
    for(cap=0;cap<=13;++cap){
        DWORD actual;
        memset(output,0x5a,sizeof(output));part=NULL;
        actual=SearchPathOem(NULL,"x.txt",NULL,cap,cap?output:NULL,&part);
        if(actual!=(cap<n?n:n-1) || outstanding)goto done;
        if(cap<n){if(output[0]!=0x5a)goto done;}
        else if(memcmp(output,expected,n) || part!=output+6 || strcmp(part,"x.txt") || output[n]!=0x5a)goto done;
    }
    if(SearchPathOem("C:\\Windows","win.ini",NULL,64,output,NULL) || outstanding)goto done;
    puts("MAPPED_SEARCH_CP932_OUTPUT_REAL_CORE_CAPACITY_FILEPART_HOST_MASK_PASS");result=0;
done:
    mapped_search=0;compat_guest_fs_bind(NULL);
    if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
    compat_guest_drives_close(context);return result;
}

int main(void)
{
    CHAR output[65536], expected[64], *part = NULL;
    DWORD actual;
    int size = WideCharToMultiByte(932, 0, full_path, -1,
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
    for (path_mode = 1; path_mode <= 2; ++path_mode) {
        memset(output, 0x5a, sizeof(output));
        if (GetFullPathNameOem("x.txt", sizeof(output), output, NULL) ||
            output[0] != 0x5a) return 6;
    }
    path_mode = 9;
    memset(output, 0x5a, sizeof(output));
    actual = 2 * (MAX_PATH - 1);
    if (GetFullPathNameOem("x.txt", actual, output, NULL) != actual + 1 ||
        output[0] != 0x5a || outstanding) return 51;
    if (GetFullPathNameOem("x.txt", actual + 1, output, NULL) != actual ||
        output[actual] || output[actual + 1] != 0x5a || outstanding) return 52;
    path_mode = 8;
    output[0] = 0x5a;
    if (GetFullPathNameOem("x.txt", sizeof(output), output, NULL) ||
        output[0] != 0x5a || outstanding) return 53;
    path_mode = 3;
    part = output;
    if (GetFullPathNameOem("x.txt", sizeof(output), output, &part) != 11 || part) return 7;
    puts("S37_DBCS_FULLPATH_LENGTH_COPY_FILEPART_SHORT_EXACT_BUFFER_OK");
    path_mode = 0;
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
        output[0] != 0x5a || part != output + 1 || outstanding) return 41;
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
                which, actual, GetLastError(), (unsigned char)(which ? fs[2] : volume[2]), outstanding);
            if (actual || GetLastError() != ERROR_MORE_DATA ||
                (which ? fs[2] : volume[2]) != 0x5a || outstanding) return 18;
        }
        if (!GetVolumeInformationOem("C:\\", volume, 3, NULL, NULL, NULL, fs, 3) ||
            (unsigned char)volume[0] != 0x95 || (unsigned char)volume[1] != 0x5c ||
            volume[2] || memcmp(volume, fs, 3) || outstanding) return 19;
        if (!GetVolumeInformationOem("C:\\", NULL, 0, NULL, NULL, NULL, NULL, 0) || outstanding) return 20;
        volume_failure = 1;
        if (GetVolumeInformationOem("C:\\", volume, 3, NULL, NULL, NULL, fs, 3) ||
            GetLastError() != ERROR_NOT_READY || outstanding) return 21;
    }
    puts("S37_DBCS_VOLUME_BOTH_CAPACITIES_OPTIONAL_FAILURE_CLEANUP_OK");
    {
        /* Force the single-byte sizing path with a CP932 converter. Each
         * destination has room for a sentinel beyond the declared capacity. */
        single_byte_size = 1;
        path_mode = 11;
        memset(output, 0x5a, sizeof(output));
        if (GetCurrentDirectoryOem(MAX_PATH, output) || output[MAX_PATH] != 0x5a) return 62;
        path_mode = 0;
        if (SearchPathOem(NULL, "x.txt", NULL, 11, output, NULL) || output[11] != 0x5a) return 63;
        if (GetShortPathNameOem("x.txt", output, 11) || output[11] != 0x5a) return 64;
        if (GetShortPathNameOem("x.txt", output, 12) != 11 || memcmp(output,expected,12)) return 66;
        single_byte_size = 0;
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
        path_mode = 10;
        memset(output, 0x5a, sizeof(output));
        if (GetCurrentDirectoryOem(MAX_PATH, output) != MAX_PATH - 1 ||
            output[MAX_PATH - 1] || output[MAX_PATH] != 0x5a) return 50;
        path_mode = 11;
        memset(output, 0x5a, sizeof(output));
        if (GetCurrentDirectoryOem(MAX_PATH, output) != MAX_PATH + 1 ||
            output[0] != 0x5a || output[MAX_PATH] != 0x5a) return 51;
        puts("S37_SIZE_MATRIX_ALL_12_PASS");
        for (path_mode = 4; path_mode <= 7; ++path_mode) {
            DWORD error = path_mode == 5 ? ERROR_NOT_READY :
                path_mode == 7 ? ERROR_NOT_ENOUGH_MEMORY : ERROR_MORE_DATA;
            fail_allocation = path_mode == 7;
            memset(output, 0x5a, sizeof(output));
            SetLastError(0);
            actual = SearchPathOem(NULL, "x.txt", NULL, 12, output, NULL);
            if (actual || GetLastError() != error || output[0] != 0x5a || outstanding) return 23;
        }
        for (path_mode = 4; path_mode <= 7; ++path_mode) {
            DWORD error = path_mode == 5 ? ERROR_NOT_READY :
                path_mode == 7 ? ERROR_NOT_ENOUGH_MEMORY : ERROR_MORE_DATA;
            fail_allocation = path_mode == 7;
            memset(output, 0x5a, sizeof(output));
            SetLastError(0);
            actual = GetShortPathNameOem("x.txt", output, 12);
            if (actual || GetLastError() != error || output[0] != 0x5a || outstanding) return 48;
        }
        puts("S37_QUERY_GROWTH_FAILURE_OVERSIZE_ALLOCATION_CLEANUP_OK");
        path_mode = 0;
        fail_allocation = 0;
        memset(output, 0x5a, sizeof(output));
        actual = GetShortPathNameOem("x.txt", output, 11);
        if (actual != 12 || output[0] != 0x5a || output[11] != 0x5a) return 24;
        for (i=0; i<sizeof(capacities)/sizeof(capacities[0]); ++i) {
            DWORD cap=capacities[i];
            memset(output,0x5a,sizeof(output));
            actual=GetShortPathNameOem("x.txt",output,cap);
            if (actual!=(cap<12 ? 12u:11u) || outstanding ||
                (cap<12 ? output[0]!=0x5a : memcmp(output,expected,12))) return 26;
        }
        if (GetShortPathNameOem("x.txt",NULL,0)!=12 || outstanding) return 27;
        conversion_status=STATUS_NO_MEMORY;
        if (GetShortPathNameOem("x.txt",output,12) || GetLastError()!=ERROR_NOT_ENOUGH_MEMORY || outstanding) return 28;
        conversion_status=0;
        memset(output, 0x5a, sizeof(output));
        /* demGetComputerName supplies 16 bytes. Seven CP932 pairs plus ASCII fit exactly. */
        actual = 16;
        computer_tail = L'A';
        if (!GetComputerNameOem(output, &actual) || actual != 15 || output[14] != 'A' ||
            output[15] || output[16] != 0x5a || outstanding) return 29;
        memset(output, 0x5a, sizeof(output));
        actual = 16;
        computer_tail = 0x8868;
        SetLastError(0);
        if (GetComputerNameOem(output, &actual) || actual != 17 || output[0] != 0x5a ||
            output[16] != 0x5a || GetLastError() != ERROR_BUFFER_OVERFLOW || outstanding) return 25;
        actual = 16;
        conversion_status = STATUS_NO_MEMORY;
        if (GetComputerNameOem(output, &actual) || actual != 17 || output[0] != 0x5a ||
            GetLastError() != ERROR_NOT_ENOUGH_MEMORY || outstanding) return 31;
        conversion_status = 0;
        actual = 16;
        computer_tail = 0;
        if (GetComputerNameOem(output, &actual) || output[0] != 0x5a ||
            GetLastError() != ERROR_INVALID_DATA || outstanding) return 30;
        fail_allocation = 1;
        if (GetComputerNameOem(output, &actual) || output[0] != 0x5a ||
            GetLastError() != ERROR_NOT_ENOUGH_MEMORY || outstanding) return 49;
        fail_allocation = 0;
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
            if (actual!=wanted || (cap<3?output[0]!=0x5a:memcmp(output,expected,3)) || outstanding)
                ++failures;
            printf("S37_ENV_DBCS cap=%lu actual=%lu expected=%lu failures=%d\n",cap,actual,wanted,failures);
        }
        if (failures) return 36;
        single_byte_size = 1;
        memset(output, 0x5a, sizeof(output));
        if (GetEnvironmentVariableOem("S37_ENV_DBCS", output, 2) || output[2] != 0x5a ||
            output[0] != 0x5a || outstanding) return 65;
        single_byte_size = 0;
        memset(output, 0x5a, sizeof(output));
        if (ExpandEnvironmentStringsOem("%S37_ENV_DBCS%", output, 3) != 3 ||
            memcmp(output, expected, 3) || output[3] != 0x5a) return 43;
        if (!SetEnvironmentVariableW(L"S37_ENV_DBCS", L"")) return 44;
        SetLastError(ERROR_ACCESS_DENIED);
        output[0]=0x5a;
        if (GetEnvironmentVariableOem("S37_ENV_DBCS",output,3) || output[0] || outstanding) return 45;
        if (GetEnvironmentVariableOem("S37_ENV_DBCS",NULL,0) != 1 || outstanding) return 46;
        if (!SetEnvironmentVariableW(L"S37_ENV_DBCS", L"\x00a7")) return 47;
        puts("S37_ENV_ANSI_ONE_OEM_TWO_BYTE_CAPACITIES_OK");
        for (environment_mode=1;environment_mode<=4;++environment_mode) {
            DWORD error=environment_mode==2?ERROR_ENVVAR_NOT_FOUND:
                environment_mode==4?ERROR_NOT_ENOUGH_MEMORY:ERROR_MORE_DATA;
            fail_allocation=environment_mode==4;
            memset(output,0x5a,sizeof(output));
            SetLastError(0);
            actual=GetEnvironmentVariableOem("S37_ENV_DBCS",output,sizeof(output));
            if (actual || GetLastError()!=error || output[0]!=0x5a || outstanding) return 37;
        }
        fail_allocation=environment_mode=0;
        if (!SetEnvironmentVariableW(L"S37_ENV_DBCS",NULL)) return 35;
        puts("S37_ENV_GROWTH_REMOVAL_OVERSIZE_ALLOCATION_CLEANUP_OK");
    }
    return mapped_search_case();
}
