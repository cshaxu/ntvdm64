/* Alternative namespace-boundary experiment, not a production DOS adapter.
 * Resolve absolute guest paths without replacing the process device map. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <wchar.h>

#define PATH_CAP 32768u
typedef struct guest_root { WCHAR *native; } guest_root;

static DWORD root_open(guest_root *root,PCWSTR path)
{
    HANDLE file=CreateFileW(path,FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS,NULL);
    BY_HANDLE_FILE_INFORMATION info;
    DWORD length,error=0;
    if(file==INVALID_HANDLE_VALUE)return GetLastError();
    if(!GetFileInformationByHandle(file,&info))error=GetLastError();
    else if(!(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY))error=ERROR_DIRECTORY;
    else {
        root->native=HeapAlloc(GetProcessHeap(),0,PATH_CAP*sizeof(WCHAR));
        if(!root->native)error=ERROR_NOT_ENOUGH_MEMORY;
        else {
            length=GetFinalPathNameByHandleW(file,root->native,PATH_CAP,VOLUME_NAME_NT);
            if(!length)error=GetLastError();
            else if(length>=PATH_CAP)error=ERROR_FILENAME_EXCED_RANGE;
        }
    }
    CloseHandle(file);
    return error;
}

static DWORD resolve(const guest_root *root,PCWSTR guest,PWSTR output)
{
    WCHAR *absolute;
    DWORD length,error=0;
    size_t base;
    if(!root->native)return ERROR_INVALID_DRIVE;
    if(!guest || !((guest[0]>=L'A' && guest[0]<=L'Z') ||
        (guest[0]>=L'a' && guest[0]<=L'z')) || guest[1]!=L':' ||
        (guest[2]!=L'\\' && guest[2]!=L'/'))return ERROR_BAD_PATHNAME;
    absolute=HeapAlloc(GetProcessHeap(),0,PATH_CAP*sizeof(WCHAR));
    if(!absolute)return ERROR_NOT_ENOUGH_MEMORY;
    length=GetFullPathNameW(guest,PATH_CAP,absolute,NULL);
    if(!length)error=GetLastError();
    else if(length>=PATH_CAP)error=ERROR_FILENAME_EXCED_RANGE;
    else {
        base=wcslen(L"\\\\?\\GLOBALROOT")+wcslen(root->native);
        if(base+length-2>=PATH_CAP)error=ERROR_FILENAME_EXCED_RANGE;
        else {
            wcscpy_s(output,PATH_CAP,L"\\\\?\\GLOBALROOT");
            wcscat_s(output,PATH_CAP,root->native);
            wcscat_s(output,PATH_CAP,absolute+2);
        }
    }
    HeapFree(GetProcessHeap(),0,absolute);
    return error;
}

static int midi(const char *phase)
{
    HMIDIOUT device=NULL;
    MMRESULT result=midiOutOpen(&device,MIDI_MAPPER,0,0,CALLBACK_NULL);
    printf("midi-%s=%u\n",phase,result);
    if(device && midiOutClose(device)!=MMSYSERR_NOERROR)return 0;
    return result==MMSYSERR_NOERROR;
}

int wmain(int argc,WCHAR **argv)
{
    guest_root root={0};
    WCHAR *path=HeapAlloc(GetProcessHeap(),0,PATH_CAP*sizeof(WCHAR));
    WCHAR *image=HeapAlloc(GetProcessHeap(),0,PATH_CAP*sizeof(WCHAR));
    WCHAR runtime_guest[]=L"O:\\MARKER.TXT";
    HANDLE file=INVALID_HANDLE_VALUE;
    DWORD error,got,marker=GetCurrentProcessId(),readback=0;
    int result=1;
    if(argc!=2 || !path || !image)return 64;
    if(!midi("baseline"))return 65;
    error=root_open(&root,argv[1]);
    if(error){printf("root-error=%lu\n",error);goto done;}
    if(resolve(&root,L"C:\\MARKER.TXT",path))goto done;
    file=CreateFileW(path,GENERIC_READ|GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
    if(file==INVALID_HANDLE_VALUE)goto done;
    if(!WriteFile(file,&marker,sizeof(marker),&got,NULL) || got!=sizeof(marker))goto done;
    CloseHandle(file);file=INVALID_HANDLE_VALUE;
    if(!GetModuleFileNameW(NULL,image,PATH_CAP) || image[1]!=L':')goto done;
    runtime_guest[0]=image[0];
    if(resolve(&root,runtime_guest,path))goto done;
    file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(file==INVALID_HANDLE_VALUE || !ReadFile(file,&readback,sizeof(readback),&got,NULL) ||
        got!=sizeof(readback) || readback!=marker)goto done;
    CloseHandle(file);file=INVALID_HANDLE_VALUE;
    puts("guest-C-and-runtime-drive-marker=PASS");
    if(resolve(&root,L"C:\\..\\WINDOWS\\win.ini",path))goto done;
    if(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES)goto done;
    error=GetLastError();
    if(error!=ERROR_FILE_NOT_FOUND && error!=ERROR_PATH_NOT_FOUND)goto done;
    puts("guest-host-Windows-hidden=PASS");
    file=CreateFileW(image,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if(file==INVALID_HANDLE_VALUE)goto done;
    CloseHandle(file);file=INVALID_HANDLE_VALUE;
    if(GetFileAttributesW(L"C:\\Windows\\win.ini")==INVALID_FILE_ATTRIBUTES)goto done;
    puts("host-Windows-and-runtime-access=PASS");
    if(!midi("after-guest-io"))goto done;
    if(resolve(&root,L"C:relative",path)!=ERROR_BAD_PATHNAME ||
        resolve(&root,L"\\\\?\\C:\\WINDOWS",path)!=ERROR_BAD_PATHNAME)goto done;
    puts("unsupported-input-rejected=PASS");
    result=0;
done:
    if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
    if(root.native)HeapFree(GetProcessHeap(),0,root.native);
    HeapFree(GetProcessHeap(),0,path);HeapFree(GetProcessHeap(),0,image);
    printf("path-boundary-result=%d\n",result);
    return result;
}
