/* GRP.EXE: bounded reader/editor for Windows 3.x PMCC Program Manager groups. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <io.h>
#include <fcntl.h>

static WORD read_u16(const BYTE *bytes, DWORD offset)
{
    return (WORD)(bytes[offset] | ((WORD)bytes[offset + 1] << 8));
}

static void write_u16(BYTE *bytes, DWORD offset, WORD value)
{
    bytes[offset] = (BYTE)value;
    bytes[offset + 1] = (BYTE)(value >> 8);
}

static BOOL read_file(const wchar_t *path, BYTE **out, DWORD *length)
{
    HANDLE file;
    DWORD read = 0;
    LARGE_INTEGER size;

    *out = NULL;
    file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return FALSE;
    if (!GetFileSizeEx(file, &size) || size.QuadPart < 0x22 || size.QuadPart > 0xffffu) {
        CloseHandle(file);
        return FALSE;
    }
    *length = (DWORD)size.QuadPart;
    if (!(*out = HeapAlloc(GetProcessHeap(), 0, *length)) ||
        !ReadFile(file, *out, *length, &read, NULL) || read != *length) {
        CloseHandle(file);
        if (*out) HeapFree(GetProcessHeap(), 0, *out);
        *out = NULL;
        return FALSE;
    }
    CloseHandle(file);
    return TRUE;
}

static BOOL write_atomic(const wchar_t *path, const BYTE *bytes, DWORD length)
{
    wchar_t temporary[MAX_PATH];
    HANDLE file;
    DWORD written = 0;
    BOOL ok;

    if (swprintf_s(temporary, MAX_PATH, L"%ls.grp-tmp", path) < 0) return FALSE;
    file = CreateFileW(temporary, GENERIC_WRITE, 0, NULL, CREATE_NEW,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return FALSE;
    ok = file != INVALID_HANDLE_VALUE &&
         WriteFile(file, bytes, length, &written, NULL) && written == length;
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    if (!ok || !MoveFileExW(temporary, path,
                            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(temporary);
        return FALSE;
    }
    return TRUE;
}

static BOOL string_length(const BYTE *bytes, DWORD length, WORD offset,
                          DWORD *value)
{
    DWORD cursor;

    if (offset >= length) return FALSE;
    for (cursor = offset; cursor < length; ++cursor) {
        if (!bytes[cursor]) {
            *value = cursor - offset;
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL group_valid(const BYTE *bytes, DWORD length, DWORD *item_count)
{
    DWORD i;
    WORD group_end;

    if (length < 0x22 || memcmp(bytes, "PMCC", 4) ||
        (*item_count = read_u16(bytes, 0x20)) > 255 ||
        0x22u + *item_count * 2u > length) return FALSE;
    /* Win3.1's cbGroup ends the pre-tag group payload.  Tag data follows it. */
    group_end = read_u16(bytes, 6);
    if (group_end < 0x22u + *item_count * 2u || group_end > length) return FALSE;
    for (i = 0; i < *item_count; ++i) {
        WORD item = read_u16(bytes, 0x22 + i * 2u);
        DWORD ignored, field;
        if (!item) continue; /* Empty slots retain their indices for item tags. */
        if ((DWORD)item + 24u > group_end) return FALSE;
        /* ITEM_DEF16 stores name, command and icon path at +18/+20/+22.
           Strings belong to the pre-tag payload; only icon path may be absent. */
        for (field=18;field<=22;field+=2) {
            WORD offset=read_u16(bytes,(DWORD)item+field);
            if (!offset && field==22) continue;
            if (!offset || offset>=group_end || !string_length(bytes,group_end,offset,&ignored)) return FALSE;
        }
    }
    for (i = group_end; i < length;) {
        WORD id, item, size;
        if (length - i < 6u) return FALSE;
        id = read_u16(bytes, i);
        item = read_u16(bytes, i + 2u);
        size = read_u16(bytes, i + 4u);
        if (id == 0xffffu && item == 0xffffu && !size)
            return i + 6u == length;
        if (size < 6u || size > length - i) return FALSE;
        /* 0x8101 is the documented Program Item working-directory tag. */
        if (id == 0x8101u && bytes[i + size - 1u]) return FALSE;
        i += size;
    }
    return TRUE;
}

/* Access one selected program-item field; selection and interpretation of the
   string are the caller's responsibility. Item indices are one-based. */
static BOOL item_field(const wchar_t *file, unsigned index, const wchar_t *field,
                       const wchar_t *value, UINT cp)
{
    BYTE *input=NULL,*output=NULL; DWORD length,count,tag,at,offset=0,oldsize=0,i,cursor;
    WORD item; char *encoded=NULL; int bytes; BOOL used=FALSE,ok=FALSE,directory;
    if (!read_file(file,&input,&length) || !group_valid(input,length,&count) || !index || index>count) goto done;
    item=read_u16(input,0x22+(index-1)*2); tag=read_u16(input,6);
    if (!item) {
        if (_wcsicmp(field,L"name") && _wcsicmp(field,L"program") &&
            _wcsicmp(field,L"icon") && _wcsicmp(field,L"directory")) goto done;
        if (!value) { wprintf(L"\n"); ok=TRUE; }
        goto done;
    }
    directory=!_wcsicmp(field,L"directory");
    if (directory) {
        for(at=tag;at+6<=length;){WORD id=read_u16(input,at),which=read_u16(input,at+2),size=read_u16(input,at+4);
            if(id==0xffff && which==0xffff && !size)break;
            if(id==0x8101 && which==index-1){if(offset)goto done;offset=at;oldsize=size;}
            at+=size;
        }
        if(!offset){if(!value){wprintf(L"\n");ok=TRUE;}goto done;}
    } else {
        DWORD member=!_wcsicmp(field,L"name")?18:!_wcsicmp(field,L"program")?20:!_wcsicmp(field,L"icon")?22:0;
        if(!member || (DWORD)item+member+2>tag)goto done;
        offset=read_u16(input,item+member);if(!offset){if(!value){wprintf(L"\n");ok=TRUE;}goto done;}if(offset>=tag)goto done;
        {DWORD n;if(!string_length(input,tag,(WORD)offset,&n))goto done;oldsize=n+1;}
    }
    if(directory && (oldsize<7 || input[offset+oldsize-1]!=0))goto done;
    if(!value){
        DWORD start=directory?offset+6:offset; int n=MultiByteToWideChar(cp,MB_ERR_INVALID_CHARS,(char*)input+start,-1,NULL,0);
        wchar_t *wide;if(!n)goto done;wide=HeapAlloc(GetProcessHeap(),0,(size_t)n*sizeof(wchar_t));if(!wide)goto done;
        if(MultiByteToWideChar(cp,MB_ERR_INVALID_CHARS,(char*)input+start,-1,wide,n)){wprintf(L"%ls\n",wide);ok=TRUE;}
        HeapFree(GetProcessHeap(),0,wide);goto done;
    }
    bytes=WideCharToMultiByte(cp,cp==CP_UTF8?WC_ERR_INVALID_CHARS:WC_NO_BEST_FIT_CHARS,value,-1,NULL,0,NULL,cp==CP_UTF8?NULL:&used);
    if(!bytes||used||bytes>65529)goto done;
    encoded=HeapAlloc(GetProcessHeap(),0,(size_t)bytes);if(!encoded)goto done;
    if(!WideCharToMultiByte(cp,cp==CP_UTF8?WC_ERR_INVALID_CHARS:WC_NO_BEST_FIT_CHARS,value,-1,encoded,bytes,NULL,cp==CP_UTF8?NULL:&used)||used)goto done;
    if(directory && oldsize==6+(DWORD)bytes && !memcmp(input+offset+6,encoded,bytes)){ok=TRUE;goto done;}
    if(!directory && oldsize==(DWORD)bytes && !memcmp(input+offset,encoded,bytes)){ok=TRUE;goto done;}
    if(directory){
        DWORD total=length-oldsize+6+(DWORD)bytes;
        if(total>65535)goto done;output=HeapAlloc(GetProcessHeap(),0,total);if(!output)goto done;
        memcpy(output,input,offset+6);write_u16(output,offset+4,(WORD)(6+bytes));memcpy(output+offset+6,encoded,bytes);
        memcpy(output+offset+6+bytes,input+offset+oldsize,length-offset-oldsize);length=total;
    }else{
        DWORD member=!_wcsicmp(field,L"name")?18:!_wcsicmp(field,L"program")?20:22,total=length+(DWORD)bytes;
        if(total>65535)goto done;output=HeapAlloc(GetProcessHeap(),0,total);if(!output)goto done;
        memcpy(output,input,tag);memcpy(output+tag,encoded,bytes);memcpy(output+tag+bytes,input+tag,length-tag);
        write_u16(output,item+member,(WORD)tag);write_u16(output,6,(WORD)(tag+bytes));length=total;
    }
    write_u16(output,4,0);cursor=0;for(i=0;i+1<length;i+=2)cursor+=read_u16(output,i);
    write_u16(output,4,(WORD)(0-cursor));ok=write_atomic(file,output,length);
done:
    if(encoded)HeapFree(GetProcessHeap(),0,encoded);if(output)HeapFree(GetProcessHeap(),0,output);
    if(input)HeapFree(GetProcessHeap(),0,input);return ok;
}
static BOOL show(const wchar_t *path)
{
    BYTE *input = NULL;
    DWORD length, item_count, i;
    BOOL ok = FALSE;

    if (!read_file(path, &input, &length) || !group_valid(input, length, &item_count)) goto done;
    for (i = 0; i < item_count; ++i) {
        WORD item = read_u16(input, 0x22 + i * 2u);
        WORD executable;
        wchar_t decoded[65536];
        if (!item) continue;
        executable = read_u16(input, (DWORD)item + 20u);
        if (!MultiByteToWideChar(GetACP(),MB_ERR_INVALID_CHARS,(const char *)input+executable,-1,decoded,65536)) goto done;
        wprintf(L"ITEM%lu=%ls\n", (unsigned long)(i + 1),decoded);
    }
    ok = TRUE;
done:
    if (input) HeapFree(GetProcessHeap(), 0, input);
    return ok;
}

int wmain(int argc, wchar_t **argv)
{
    BOOL ok;
    _setmode(_fileno(stdout),_O_U8TEXT);

    if (argc==3 && !_wcsicmp(argv[1],L"count")) {
        BYTE *input=NULL; DWORD length,count=0; BOOL valid=read_file(argv[2],&input,&length) && group_valid(input,length,&count);
        if(valid)wprintf(L"%lu\n",(unsigned long)count);
        if(input)HeapFree(GetProcessHeap(),0,input);return valid?0:1;
    }
    if (argc>=5 && (!_wcsicmp(argv[1],L"get") || !_wcsicmp(argv[1],L"set"))) {
        BOOL set=!_wcsicmp(argv[1],L"set"); int base=set?6:5; UINT cp=GetACP(); wchar_t *end;
        unsigned long index=wcstoul(argv[3],&end,10);
        if(!*argv[3] || *end || index>255 || (argc!=base && argc!=base+2)) return 64;
        if(argc==base+2){unsigned long n=wcstoul(argv[base+1],&end,10);
            if(wcscmp(argv[base],L"--codepage") || !*argv[base+1] || *end || n>65535 || !IsValidCodePage((UINT)n))return 64;cp=(UINT)n;}
        return item_field(argv[2],(unsigned)index,argv[4],set?argv[5]:NULL,cp)?0:1;
    }
    if (argc == 3 && !_wcsicmp(argv[1], L"show")) {
        ok = show(argv[2]);
        if (!ok) fwprintf(stderr, L"GRP.EXE: invalid group %ls\n", argv[2]);
        return ok ? 0 : 1;
    }
    fwprintf(stderr,L"GRP.EXE count FILE | get FILE ITEM FIELD | set FILE ITEM FIELD VALUE [--codepage N]\n");
    return 64;
}
