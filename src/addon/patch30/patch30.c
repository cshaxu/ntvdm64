/* Win3.0 NTDOS SFT adaptation; exact-image, offline staging only. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <stdio.h>
#include <string.h>
#pragma comment(lib, "bcrypt.lib")
static const struct kernel_patch {
    const char *original;
    const char *adapted;
    DWORD offset;
} kernels[] = {
    {"45F32B87821739C9449D6F2BFF510DE2B86AF86864B9771C688E933C983E9028",
     "69ABF13D7A5CB23B610A9133C5C8703D1C9BE14496695ACDE6F2781BF66CA7EC", 0xbe95},
    {"A05E65372579C7EE702C2986A19E22A09729DA2C29447855A5EEBD7749E8CE67",
     "7501F6A4FAB6E21E862E01878F7DBF6143F09714FEDC8CECE08E93279F235BFF", 0x99f9},
    {"824C1E0E85AE7EEE2B8313C3347852BF94BB1A458A61362204AD4B3B77047CDC",
     "C55A237FAC02669D4AE384DA2609A55A59071C8436FCEA5083C23C971F0F017A", 0x9fa9},
    {"EFBCBDDB561F8CDF5C4BB2FAD0B1D9AC4148E172AC939E9CD60FE1555266E6A7",
     "57A5F3ECA8872EC9DBA5C33286464971CD690390DF378C98C14A5B0089339D42", 0x2831e}
};
static BOOL sha256(const wchar_t *path, char output[65])
{
    BCRYPT_ALG_HANDLE algorithm = NULL; BCRYPT_HASH_HANDLE hash = NULL;
    BYTE digest[32], buffer[8192], *object = NULL;
    DWORD object_length = 0, returned, read = 0; HANDLE file = INVALID_HANDLE_VALUE;
    BOOL result = FALSE; unsigned int index;
    file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (file == INVALID_HANDLE_VALUE || BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, NULL, 0) < 0 ||
        BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH, (PUCHAR)&object_length, sizeof(object_length), &returned, 0) < 0 ||
        !(object = (BYTE *)HeapAlloc(GetProcessHeap(), 0, object_length)) ||
        BCryptCreateHash(algorithm, &hash, object, object_length, NULL, 0, 0) < 0) goto done;
    for (;;) { if (!ReadFile(file, buffer, sizeof(buffer), &read, NULL)) goto done; if (!read) break; if (BCryptHashData(hash, buffer, read, 0) < 0) goto done; }
    if (BCryptFinishHash(hash, digest, sizeof(digest), 0) < 0) goto done;
    for (index = 0; index < ARRAYSIZE(digest); ++index) sprintf_s(output + index * 2, 65 - index * 2, "%02X", digest[index]);
    result = TRUE;
done:
    if (hash) BCryptDestroyHash(hash); if (algorithm) BCryptCloseAlgorithmProvider(algorithm, 0);
    if (object) HeapFree(GetProcessHeap(), 0, object); if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    return result;
}

static BOOL read_all(const wchar_t *path, BYTE **output, DWORD *length)
{
    HANDLE file; DWORD read = 0; *output = NULL;
    file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (file == INVALID_HANDLE_VALUE) return FALSE;
    *length = GetFileSize(file, NULL);
    if (*length == INVALID_FILE_SIZE || !(*output = (BYTE *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (SIZE_T)*length + 1)) ||
        !ReadFile(file, *output, *length, &read, NULL) || read != *length) { if (*output) HeapFree(GetProcessHeap(), 0, *output); *output = NULL; CloseHandle(file); return FALSE; }
    CloseHandle(file); return TRUE;
}

static BOOL replace_candidate(const wchar_t *target, const BYTE *bytes, DWORD length, const char *expected)
{
    wchar_t temporary[MAX_PATH]; HANDLE file = INVALID_HANDLE_VALUE; DWORD written; char actual[65] = {0}; BOOL ok = FALSE;
    if (swprintf_s(temporary, ARRAYSIZE(temporary), L"%ls.PATCH30", target) < 0 ||
        (file = CreateFileW(temporary, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL)) == INVALID_HANDLE_VALUE ||
        !WriteFile(file, bytes, length, &written, NULL) || written != length) goto done;
    CloseHandle(file); file = INVALID_HANDLE_VALUE;
    if (!sha256(temporary, actual) || _stricmp(actual, expected) ||
        !MoveFileExW(temporary, target, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) goto done;
    ok = TRUE;
done:
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    if (!ok) DeleteFileW(temporary);
    return ok;
}


int wmain(int argc, wchar_t **argv)
{
    static const BYTE before[]={0x33,0xdb,0x3c,0x0a,0x73,0x22,0x3c,0x03};
    static const BYTE after[]={0xbb,0x21,0x00,0xeb,0x23};
    static const BYTE vmm_before[]={0x6a,0,0x6a,4,0xcd,0x20,0xa9,0,1,0};
    static const BYTE vmm_after[]={0xba,0x21,0,0,0,0xe9,0x17,1,0,0};
    BYTE *image=NULL;
    DWORD length=0;
    char hash[65];
    BOOL ok=FALSE;
    const struct kernel_patch *patch=NULL;
    unsigned int index;
    if (argc!=2) { fwprintf(stderr,L"Usage: patch30.EXE kernel-or-WIN386.EXE\n");return 64; }
    if (!sha256(argv[1],hash)) return 2;
    for (index=0;index<ARRAYSIZE(kernels);++index) {
        if (!_stricmp(hash,kernels[index].adapted)) return 0;
        if (!_stricmp(hash,kernels[index].original)) patch=&kernels[index];
    }
    if (!patch) {
        fwprintf(stderr,L"patch30: unrecognized original kernel; unchanged\n");return 3;
    }
    if (!read_all(argv[1],&image,&length)) return 2;
    if (patch->offset==0x2831e) {
        /* VMM's independent CON-name spacing probe. Join the original
         * store at 2843F without opening handles or allocating scratch RAM. */
        if (length>=patch->offset+sizeof(vmm_before) &&
            !memcmp(image+patch->offset,vmm_before,sizeof(vmm_before))) {
            memcpy(image+patch->offset,vmm_after,sizeof(vmm_after));
            ok=replace_candidate(argv[1],image,length,patch->adapted);
        }
    } else if (length>=patch->offset+sizeof(before) && !memcmp(image+patch->offset,before,sizeof(before))) {
        /* Supply the 33-byte NTDOS SFT stride, then join the original
         * store and subsequent version-specific handling. */
        memcpy(image+patch->offset,after,sizeof(after));
        /* Like patch31: the DOS stub locates its aligned NE header itself.
         * Hide only the external pointer so host EXEC does not launch this
         * guest kernel as an independent WOW application. */
        if (patch->offset==0x9fa9 || patch->offset==0xbe95) {
            if (memcmp(image+0x3c,"\x00\x04\x00\x00",4) ||
                memcmp(image+0x400,"NE",2)) {
                HeapFree(GetProcessHeap(),0,image);
                return 4;
            }
            image[0x3d]=0;
        }
        ok=replace_candidate(argv[1],image,length,patch->adapted);
    }
    HeapFree(GetProcessHeap(),0,image);
    return ok ? 0 : 4;
}
