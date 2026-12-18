/* Local Base client scratch storage. The private RPC carries copied fields. */
#include <windows.h>
#include "compat/include/base_capture.h"
#include <stdio.h>
#include <string.h>

static unsigned checks, failures;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; \
    printf("FAIL %u %s\n", (unsigned)__LINE__, #x); } } while (0)

static void check_fields(ULONG count, ULONG size)
{
    struct _CSR_CAPTURE_HEADER *capture = CsrAllocateCaptureBuffer(count, size);
    struct { PVOID value; ULONG guard; } fields[9];
    ULONG i;

    CHECK(capture != NULL);
    if (!capture) return;
    for (i = 0; i < count; ++i) {
        ULONG bytes = i + 1;
        SIZE_T rounded = (bytes + sizeof(void *) - 1) & ~(sizeof(void *) - 1);
        fields[i].guard = 0x55555555;
        CHECK(CsrAllocateMessagePointer(capture, bytes, &fields[i].value) == rounded);
        CHECK(fields[i].guard == 0x55555555);
        CHECK(fields[i].value && (ULONG_PTR)fields[i].value % sizeof(void *) == 0);
        if (fields[i].value) memset(fields[i].value, i + 1, bytes);
    }
    for (i = 0; i < count; ++i) {
        ULONG j;
        if (fields[i].value)
            for (j = 0; j <= i; ++j)
                CHECK(((BYTE *)fields[i].value)[j] == i + 1);
    }
    CsrFreeCaptureBuffer(capture);
}

int main(void)
{
    DWORD before, after;
    ULONG count;
    struct _CSR_CAPTURE_HEADER *capture;

    CHECK(GetProcessHandleCount(GetCurrentProcess(), &before));
    for (count = 1; count <= 9; ++count) {
        check_fields(count, 256);
        check_fields(count, count * (count + 1) / 2);
    }
    /* An empty option and two separate strings can exceed the host CSR heap. */
    capture = CsrAllocateCaptureBuffer(3, 65538);
    CHECK(capture != NULL);
    if (capture) {
        PVOID empty = capture, first = NULL, second = NULL;
        CHECK(CsrAllocateMessagePointer(capture, 0, &empty) == 0 && !empty);
        CHECK(CsrAllocateMessagePointer(capture, 32769, &first) >= 32769 && first);
        CHECK(CsrAllocateMessagePointer(capture, 32769, &second) >= 32769 && second);
        if (first && second) {
            memset(first, 'A', 32769);
            memset(second, 'B', 32769);
            CHECK(((BYTE *)first)[32768] == 'A' && ((BYTE *)second)[32768] == 'B');
        }
        CsrFreeCaptureBuffer(capture);
    }
    CHECK(CsrAllocateCaptureBuffer(1, MAXLONG) == NULL);
    CHECK(CsrAllocateCaptureBuffer(MAXDWORD, 1) == NULL);
    capture = CsrAllocateCaptureBuffer(1, 1);
    CHECK(capture != NULL);
    if (capture) {
        PVOID field = capture;
        CHECK(CsrAllocateMessagePointer(capture, 32, &field) == 0 && !field);
        CHECK(CsrAllocateMessagePointer(capture, 1, &field) == sizeof(void *) && field);
        CsrFreeCaptureBuffer(capture);
    }
    CHECK(GetProcessHandleCount(GetCurrentProcess(), &after) && before == after);
    printf("native capture bits=%u checks=%u failures=%u\n",
           (unsigned)(8 * sizeof(void *)), checks, failures);
    return failures ? 1 : 0;
}
