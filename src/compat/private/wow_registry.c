#include <nt.h>
#include <ctype.h>
#include <wchar.h>
#include "compat/include/mvdm_shadow_registry.h"
#include "compat/include/system_root.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#undef RegCloseKey

typedef struct Value {
    struct Value *next;
    char *name;
    DWORD type, data_size; BOOL quoted,deleted;
    BYTE *data;
} Value;
typedef struct View {
    struct View *next;
    HKEY handle,root;
    char *path;
    Value *values;
    BOOL deleted;
} View;
static View *openKeys;
static ULONG_PTR serial;
static SRWLOCK lock = SRWLOCK_INIT;
typedef struct {char *contents; DWORD size,base_size; View *keys;} shadow_image;
static shadow_image image;
static const char shadow_overlay_header[]=";NTVDM64-OVERLAY-V1\r\n";

static void discard(View *key)
{
    while(key->values){
        Value *v=key->values;
        key->values=v->next;
        free(v);
    }
    free(key->path);free(key);
}

static void release_image(shadow_image *state)
{
    while(state->keys){
        View *k=state->keys;
        state->keys=k->next;
        discard(k);
    }
    free(state->contents);
    *state=(shadow_image){0};
}

void ntvdm_shadow_registry_shutdown(void)
{
    while(openKeys){
        View *k=openKeys;
        openKeys=k->next;
        discard(k);
    }
    release_image(&image);
}

static LONG put(View *key,PCSTR name,DWORD kind,const void *data,DWORD size)
{
    Value **p=&key->values;
    while(*p && _stricmp((*p)->name,name))p=&(*p)->next;
    Value *old=*p;
    if(!data)*p=old?old->next:NULL;
    else{
        size_t n=strlen(name)+1;
        if(n>SIZE_MAX-sizeof(Value)||size>SIZE_MAX-sizeof(Value)-n)return ERROR_ARITHMETIC_OVERFLOW;
        Value *v=malloc(sizeof(Value)+size+n);
        if(!v)return ERROR_NOT_ENOUGH_MEMORY;
        v->data=(BYTE *)(v+1);
        v->name=(char *)v->data+size;
        memcpy(v->name,name,n);
        memcpy(v->data,data,size);
        v->quoted=v->deleted=FALSE;v->type=kind;v->data_size=size;v->next=old?old->next:NULL;
        *p=v;
    }
    free(old);
    return 0;
}

static const char classes[]="HKEY_CLASSES_ROOT\\";
static View *find_key(PCSTR path)
{
    View *key=image.keys;
    while(key && _stricmp(key->path,path))key=key->next;
    return key;
}

static View *ensure_key(PCSTR path)
{
    View *key=find_key(path);
    if(key)return key;
    key=calloc(1,sizeof(*key));
    if(!key)return NULL;
    key->path=_strdup(path);
    if(!key->path){free(key);return NULL;}
    View **slot=&image.keys;
    while(*slot)slot=&(*slot)->next;
    return *slot=key;
}

static char *base_text(void)
{
    char *s=malloc(image.base_size+1);
    if(!s)return NULL;
    if(image.base_size)memcpy(s,image.contents,image.base_size);
    s[image.base_size]=0;
    for(char *r=s,*w=s;;){
        if(*r=='\\' && (r[1]=='\r'||r[1]=='\n')){r+=1+strspn(r+1,"\r\n \t");continue;}
        if(!(*w++=*r++))return s;
    }
}

static int decode(char *s)
{
    int i=0;
    char *dst=s;
    while(*s){
        if(!isxdigit((unsigned char)s[0])||!isxdigit((unsigned char)s[1]))return -1;
        char byte[]={s[0],s[1],0};
        dst[i++]=(char)strtoul(byte,NULL,16);
        s+=2;
    }
    dst[i]=0;
    return i;
}

static LONG parse_record(char *s)
{
    BOOL key=!strncmp(s,";K:",3);
    if((!key && strncmp(s,";V:",3)) || (s[3]!='0' && s[3]!='1') || s[4]!=':')return ERROR_BAD_FORMAT;
    BOOL deleted=s[3]=='1';
    char *path=s+5,*name=NULL,*data=NULL;
    DWORD type=0;
    int length=0;
    if(!key){
        if(strspn(path,"0123456789abcdefABCDEF")!=8 || path[8]!=':')return ERROR_BAD_FORMAT;
        type=strtoul(path,NULL,16);
        path+=9;
        name=strchr(path,':');
        if(!name)return ERROR_BAD_FORMAT;
        *name++=0;
        data=strchr(name,':');
        if(!data)return ERROR_BAD_FORMAT;
        *data++=0;
        int n=decode(name);
        length=decode(data);
        if(n<0 || n!=(int)strlen(name)||length<0)return ERROR_BAD_FORMAT;
    }
    int n=decode(path);
    if(n<0 || n!=(int)strlen(path) || _strnicmp(path,classes,sizeof(classes)-1))return ERROR_BAD_FORMAT;
    View *k=ensure_key(path+sizeof(classes)-1);
    if(!k)return ERROR_NOT_ENOUGH_MEMORY;
    if(key){k->deleted=deleted;return 0;}
    LONG rc=put(k,name,type,data,(DWORD)length);
    if(!rc && deleted)for(Value *v=k->values;v;v=v->next)
        if(!_stricmp(v->name,name)){v->deleted=TRUE;break;}
    return rc;
}

/* Read only into an empty unpublished image under the commit lock. */
static LONG read_image(void)
{
    WCHAR file[MAX_PATH];
    LONG rc=compat_product_path_w(L"system32\\NTVDM.REG",file,MAX_PATH);
    if(rc)return rc;
    HANDLE h=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,0,NULL);
    if(h==INVALID_HANDLE_VALUE)return GetLastError()==ERROR_FILE_NOT_FOUND?0:GetLastError();
    LARGE_INTEGER bytes;
    DWORD got=0;
    if(!GetFileSizeEx(h,&bytes))rc=GetLastError();
    else if(bytes.QuadPart>65535)rc=ERROR_FILE_TOO_LARGE;
    else if(!(image.contents=malloc(bytes.LowPart+1)))rc=ERROR_NOT_ENOUGH_MEMORY;
    else if(!ReadFile(h,image.contents,bytes.LowPart,&got,NULL))rc=GetLastError();
    else if(got!=bytes.LowPart || memchr(image.contents,0,got))rc=ERROR_BAD_FORMAT;
    CloseHandle(h);
    if(rc)return rc;
    image.size=image.base_size=got;
    image.contents[got]=0;
    char *marker=strstr(image.contents,shadow_overlay_header);
    if(!marker || (marker!=image.contents && marker[-1]!='\n'))return 0;
    image.base_size=(DWORD)(marker-image.contents);
    char *ctx;
    for(char *s=strtok_s(marker+sizeof(shadow_overlay_header)-1,"\r\n",&ctx);s && !rc;s=strtok_s(NULL,"\r\n",&ctx))
        rc=parse_record(s);
    return rc;
}

static HANDLE enter_commit(void)
{
    HANDLE gate=CreateMutexW(NULL,FALSE,L"Local\\NTVDM64.Registry.Commit.1");
    if(!gate)return NULL;
    DWORD wait=WaitForSingleObject(gate,INFINITE);
    if(wait==WAIT_FAILED){DWORD e=GetLastError();CloseHandle(gate);SetLastError(e);return NULL;}
    return gate;
}

BOOL ntvdm_shadow_registry_initialize(void)
{
    HANDLE gate=enter_commit();
    if(!gate)return FALSE;
    LONG rc=read_image();
    ReleaseMutex(gate);CloseHandle(gate);
    if(rc){release_image(&image);SetLastError(rc);}
    return !rc;
}


static LONG baseline(View *key,HKEY root,PCSTR path)
{
    HKEY h;
    DWORD maxName,maxSize;
    LONG rc=RegOpenKeyExA(root,path,0,KEY_QUERY_VALUE,&h);
    if(rc)return rc;
    rc=RegQueryInfoKeyA(h,NULL,NULL,NULL,NULL,NULL,NULL,NULL,&maxName,&maxSize,NULL,NULL);
    if(!rc){
        char *name=malloc(maxName+1);
        BYTE *data=malloc(maxSize+1);
        if(!name||!data)rc=ERROR_NOT_ENOUGH_MEMORY;
        for(DWORD i=0;!rc;++i){
            DWORD n=maxName+1,bytes=maxSize,kind;
            rc=RegEnumValueA(h,i,name,&n,NULL,&kind,data,&bytes);
            if(rc==ERROR_NO_MORE_ITEMS){rc=0;break;}
            if(!rc)rc=put(key,name,kind,data,bytes);
        }
        free(data);free(name);
    }
    RegCloseKey(h);
    return rc;
}

static LONG property(View *key,char *line)
{
    char *name=line,*p;
    if(!strncmp(line,"@=",2)){*line=0;p=line+2;}
    else if(*line=='"' && (p=strstr(++name,"\"="))){*p=0;p+=2;}
    else return ERROR_INVALID_DATA;
    if(!strcmp(p,"-"))return put(key,name,0,NULL,0);
    if(*p=='"'){
        char *src=p+1,*dst=p;
        while(*src && *src!='"'){
            if(*src=='\\' && src[1])++src;
            *dst++=*src++;
        }
        if(*src!='"')return ERROR_INVALID_DATA;
        *dst=0;
        LONG rc=put(key,name,REG_SZ,p,(DWORD)(dst-p+1));
        if(!rc)for(Value *v=key->values;v;v=v->next)
            if(!_stricmp(name,v->name)){v->quoted=TRUE;break;}
        return rc;
    }
    DWORD kind=REG_BINARY;
    if(!_strnicmp(p,"dword:",6)){
        char *end;
        DWORD v=strtoul(p+6,&end,16);
        return end==p+6||*end?ERROR_INVALID_DATA:put(key,name,REG_DWORD,&v,sizeof(v));
    }
    if(!_strnicmp(p,"hex:",4))p+=4;
    else if(!_strnicmp(p,"hex(",4)){
        char *end;
        kind=strtoul(p+4,&end,16);
        if(end==p+4||strncmp(end,"):",2))return ERROR_INVALID_DATA;
        p=end+2;
    }else return ERROR_INVALID_DATA;
    BYTE *dest=(BYTE*)p;
    DWORD n=0;
    while(*p){
        char *end;
        DWORD b=strtoul(p,&end,16);
        if(end==p||b>255||(*end && *end!=','))return ERROR_INVALID_DATA;
        dest[n++]=(BYTE)b;
        p=*end?end+1:end;
    }
    return put(key,name,kind,dest,n);
}

static PCSTR descendant(PCSTR parent,PCSTR path)
{
    size_t n=strlen(parent);
    if(!n)return path;
    return !_strnicmp(parent,path,n) && path[n]=='\\'?path+n+1:NULL;
}

static LONG load(View *key,HKEY root,PCSTR path)
{
    static PCSTR const allow[]={
        "Software\\Microsoft\\Windows NT\\CurrentVersion\\WOW\\Compatibility",
        "Software\\Microsoft\\Windows\\CurrentVersion\\Setup",
        "SYSTEM\\CurrentControlSet\\Control\\WOW",
        "SYSTEM\\CurrentControlSet\\Control\\WOW\\CpuEnv",
        "SYSTEM\\CurrentControlSet\\Control\\Keyboard Layout\\DosKeybCodes",
        "SYSTEM\\CurrentControlSet\\Control\\Keyboard Layout\\DosKeybIDs",
        "SYSTEM\\CurrentControlSet\\Control\\VirtualDeviceDrivers"
    };
    if(root==HKEY_LOCAL_MACHINE){
        if(!_stricmp(path,"HARDWARE\\DEVICEMAP\\SERIALCOMM")){
            char port[]="COM1",device[1024];
            for(;port[3]<='9';++port[3]){
                if(QueryDosDeviceA(port,device,ARRAYSIZE(device))){
                    LONG rc=put(key,port,REG_SZ,port,sizeof(port));
                    if(rc)return rc;
                }
            }
            return key->values?0:ERROR_FILE_NOT_FOUND;
        }
        size_t i=0;
        while(i<ARRAYSIZE(allow) && _stricmp(path,allow[i]))++i;
        if(i==ARRAYSIZE(allow))return ERROR_FILE_NOT_FOUND;
    }else if(root!=HKEY_CLASSES_ROOT)return ERROR_FILE_NOT_FOUND;
    LONG rc=baseline(key,root,path);
    if(!image.contents || (rc && rc!=ERROR_FILE_NOT_FOUND && rc!=ERROR_PATH_NOT_FOUND))return rc;
    char *text=base_text(),*context;
    if(!text)return ERROR_NOT_ENOUGH_MEMORY;
    PCSTR prefix=root==HKEY_LOCAL_MACHINE?"HKEY_LOCAL_MACHINE\\":"HKEY_CLASSES_ROOT\\";
    BOOL match=FALSE;
    for(char *s=strtok_s(text,"\r\n",&context);s;s=strtok_s(NULL,"\r\n",&context)){
        if(*s=='['){
            char *end=strrchr(++s,']');
            if(end)*end=0;
            if(end && *s=='-' && !_strnicmp(s+1,prefix,strlen(prefix)) && !_stricmp(s+1+strlen(prefix),path)){
                while(key->values)put(key,key->values->name,0,NULL,0);
                rc=ERROR_FILE_NOT_FOUND;
            }
            match=end && !_strnicmp(s,prefix,strlen(prefix)) && !_stricmp(s+strlen(prefix),path);
            if(match || (end && root==HKEY_CLASSES_ROOT && !_strnicmp(s,classes,sizeof(classes)-1)
                && descendant(path,s+sizeof(classes)-1)))rc=0;
        }else if(match && (*s=='@'||*s=='"')){
            rc=property(key,s);
            if(rc)break;
        }
    }
    free(text);
    if(root==HKEY_CLASSES_ROOT && (!rc||rc==ERROR_FILE_NOT_FOUND||rc==ERROR_PATH_NOT_FOUND)){
        View *overlay=find_key(path);
        if(!overlay && rc)for(View *k=image.keys;k;k=k->next)
            if(descendant(path,k->path))return 0;
        if(overlay){
            if(overlay->deleted)return ERROR_FILE_NOT_FOUND;
            rc=0;
            for(Value *v=overlay->values;v && !rc;v=v->next)
                rc=put(key,v->name,v->type,v->deleted?NULL:v->data,v->data_size);
        }
    }
    return rc;
}

static View **lookup(HKEY h)
{
    View **k=&openKeys;
    while(*k && (*k)->handle!=h)k=&(*k)->next;
    return k;
}

LSTATUS WINAPI ntvdm_shadow_reg_close_key(HKEY h)
{
    AcquireSRWLockExclusive(&lock);
    View **slot=lookup(h),*k=*slot;
    if(k)*slot=k->next;
    ReleaseSRWLockExclusive(&lock);
    if(!k)return ERROR_INVALID_HANDLE;
    discard(k);
    return 0;
}

static LONG readValue(Value *v,DWORD *kind,BYTE *data,DWORD *size)
{
    if(data&&!size)return ERROR_INVALID_PARAMETER;
    if(kind)*kind=v->type;
    if(size){
        DWORD cap=data?*size:0;
        *size=v->data_size;
        if(data){
            if(cap<v->data_size)return ERROR_MORE_DATA;
            if(v->data_size)memcpy(data,v->data,v->data_size);
        }
    }
    return 0;
}

LSTATUS WINAPI RegQueryValueEx(HKEY h,PCSTR name,DWORD *reserved,DWORD *kind,BYTE *data,DWORD *size)
{
    if(reserved)return ERROR_INVALID_PARAMETER;
    AcquireSRWLockShared(&lock);
    LONG rc=ERROR_INVALID_HANDLE; __try {
    View *k=*lookup(h);
    rc=k?ERROR_FILE_NOT_FOUND:ERROR_INVALID_HANDLE;
    if(k)for(Value *v=k->values;v;v=v->next)
        if(!_stricmp(v->name,name?name:"")){rc=readValue(v,kind,data,size);break;}
    } __finally {ReleaseSRWLockShared(&lock);}
    return rc;
}

LSTATUS WINAPI RegEnumValue(HKEY h,DWORD index,PSTR name,DWORD *len,DWORD *reserved,DWORD *kind,BYTE *data,DWORD *size)
{
    if(reserved||!name||!len)return ERROR_INVALID_PARAMETER;
    AcquireSRWLockShared(&lock);
    View *k=*lookup(h);
    LONG rc=k?ERROR_NO_MORE_ITEMS:ERROR_INVALID_HANDLE;
    if(k)for(Value *v=k->values;v;v=v->next){
        if(index--)continue;
        DWORD n=(DWORD)strlen(v->name);
        if(*len<=n)rc=ERROR_MORE_DATA;
        else{memcpy(name,v->name,n+1);*len=n;rc=readValue(v,kind,data,size);}
        break;
    }
    ReleaseSRWLockShared(&lock);
    return rc;
}

/* A grandchild implies a parent even after the leaf is deleted. Only
 * an explicit deletion at this depth removes the parent itself. */
static LONG append_child(View *names,PCSTR parent,PCSTR path,BOOL deleted)
{
    PCSTR p=descendant(parent,path);
    if(!p || !*p)return 0;
    size_t n=strcspn(p,"\\");
    if(p[n]){
        size_t ancestor=(size_t)(p-path)+n;
        char *part=malloc(ancestor+1);
        if(!part)return ERROR_NOT_ENOUGH_MEMORY;
        memcpy(part,path,ancestor);part[ancestor]=0;
        View *key=find_key(part);
        LONG rc=key && key->deleted?0:put(names,part+(p-path),0,"",0);
        free(part);return rc;
    }
    return put(names,p,0,deleted?NULL:"",0);
}

static LONG child(PCSTR path,DWORD index,char *out,DWORD cap,DWORD *count,DWORD *longest)
{
    if(!image.contents)return count?0:ERROR_NO_MORE_ITEMS;
    char *s=base_text(),*ctx;
    if(!s)return ERROR_NOT_ENOUGH_MEMORY;
    View names={0};
    LONG rc=0;
    for(char *line=strtok_s(s,"\r\n",&ctx);line && !rc;line=strtok_s(NULL,"\r\n",&ctx)){
        if(*line!='[')continue;
        BOOL deleted=line[1]=='-';
        char *p=line+1+deleted,*end=strrchr(p,']');
        if(!end || _strnicmp(p,classes,sizeof(classes)-1))continue;
        *end=0;
        rc=append_child(&names,path,p+sizeof(classes)-1,deleted);
    }
    for(View *k=image.keys;k && !rc;k=k->next)
        rc=append_child(&names,path,k->path,k->deleted);
    if(!rc && !count)rc=ERROR_NO_MORE_ITEMS;
    while(names.values){
        Value *v=names.values;
        names.values=v->next;
        DWORD n=(DWORD)strlen(v->name);
        if(count){++*count;*longest=max(*longest,n);}
        else if(!index-- && rc==ERROR_NO_MORE_ITEMS){
            if(n>=cap)rc=ERROR_MORE_DATA;
            else{memcpy(out,v->name,n+1);rc=0;}
        }
        free(v);
    }
    free(s);return rc;
}
LSTATUS WINAPI RegQueryInfoKey(HKEY h,PSTR cls,DWORD *len,DWORD *reserved,DWORD *children,DWORD *maxChild,
    DWORD *maxClass,DWORD *count,DWORD *maxName,DWORD *maxSize,DWORD *desc,FILETIME *written)
{
    if(reserved||(cls&&!len))return ERROR_INVALID_PARAMETER;
    AcquireSRWLockShared(&lock);
    View *k=*lookup(h);
    DWORD n=0,maxN=0,maxS=0,subs=0,longest=0;
    LONG rc=k && k->root==HKEY_CLASSES_ROOT && (children||maxChild)?
        child(k->path,0,NULL,0,&subs,&longest):0;
    if(k)for(Value *v=k->values;v;v=v->next){
        ++n;maxN=max(maxN,(DWORD)strlen(v->name));maxS=max(maxS,v->data_size);
    }
    ReleaseSRWLockShared(&lock);
    if(!k)return ERROR_INVALID_HANDLE;
    if(rc)return rc;
    if(cls && *len)*cls=0;
    if(len)*len=0;
    if(count)*count=n;
    if(maxName)*maxName=maxN;
    if(maxSize)*maxSize=maxS;
    if(children)*children=subs;
    if(maxChild)*maxChild=longest;
    if(maxClass)*maxClass=0;
    if(desc)*desc=0;
    if(written)ZeroMemory(written,sizeof(*written));
    return 0;
}


static NTSTATUS section_from_nt_name(const UNICODE_STRING *name,char *section,DWORD cap)
{
    static const WCHAR prefix[]=L"\\REGISTRY\\MACHINE\\";
    static const char root[]="HKEY_LOCAL_MACHINE\\";
    int n=name->Length/2-(int)ARRAYSIZE(prefix)+1;
    if(!name->Buffer || (name->Length&1) || name->Length>name->MaximumLength || n<=0 ||
        _wcsnicmp(name->Buffer,prefix,ARRAYSIZE(prefix)-1) || cap<=sizeof(root))
        return STATUS_OBJECT_NAME_NOT_FOUND;
    PCWSTR path=name->Buffer+ARRAYSIZE(prefix)-1;
    if(wmemchr(path,0,n))return STATUS_INVALID_PARAMETER;
    int len=WideCharToMultiByte(CP_ACP,0,path,n,section+sizeof(root)-1,cap-sizeof(root),NULL,NULL);
    if(!len)return STATUS_BUFFER_TOO_SMALL;
    memcpy(section,root,sizeof(root)-1);
    section[sizeof(root)-1+len]=0;
    return STATUS_SUCCESS;
}

NTSTATUS NTAPI ntvdm_shadow_nt_open_key(HANDLE *out,ACCESS_MASK access,POBJECT_ATTRIBUTES a)
{
    char section[MAX_PATH];
    if(!out||!a||a->RootDirectory||!a->ObjectName)return STATUS_INVALID_PARAMETER;
    *out=NULL;
    NTSTATUS rc=section_from_nt_name(a->ObjectName,section,sizeof(section));
    if(!NT_SUCCESS(rc))return rc;
    HKEY k;
    LONG status=RegOpenKeyEx(HKEY_LOCAL_MACHINE,section+sizeof("HKEY_LOCAL_MACHINE\\")-1,0,access,&k);
    if(!status)*out=k;
    return status==ERROR_SUCCESS?STATUS_SUCCESS:status==ERROR_ACCESS_DENIED?STATUS_ACCESS_DENIED:
        status==ERROR_NOT_ENOUGH_MEMORY?STATUS_NO_MEMORY:STATUS_OBJECT_NAME_NOT_FOUND;
}

NTSTATUS NTAPI ntvdm_shadow_nt_close(HANDLE key)
{
    return ntvdm_shadow_reg_close_key((HKEY)key)?STATUS_INVALID_HANDLE:STATUS_SUCCESS;
}

NTSTATUS NTAPI ntvdm_shadow_nt_enumerate_value_key(HANDLE h,ULONG index,ULONG kind,PVOID buffer,ULONG bytes,PULONG needed)
{
    if(kind!=KeyValueFullInformation)return STATUS_UNSUCCESSFUL;
    if(!needed||(!buffer&&bytes))return STATUS_INVALID_PARAMETER;
    AcquireSRWLockShared(&lock);
    View *k=*lookup((HKEY)h);
    NTSTATUS status=k?STATUS_NO_MORE_ENTRIES:STATUS_INVALID_HANDLE;
    if(k)for(Value *v=k->values;v;v=v->next){
        if(index--)continue;
        const BOOL str=v->type==REG_SZ||v->type==REG_MULTI_SZ||v->type==REG_EXPAND_SZ;
        int name=(int)strlen(v->name);
        int chars=MultiByteToWideChar(CP_ACP,0,v->name,name,NULL,0);
        DWORD native_size=v->data_size-v->quoted; int data=str?MultiByteToWideChar(CP_ACP,0,(PCSTR)v->data,native_size,NULL,0):0;
        if((name&&!chars)||(str&&native_size&&!data)){status=STATUS_INVALID_PARAMETER;break;}
        ULONG off=(FIELD_OFFSET(KEY_VALUE_FULL_INFORMATION,Name)+chars*2u+3u)&~3u;
        ULONG size=str?data*2u:v->data_size;
        if(size>MAXDWORD-off){status=STATUS_INTEGER_OVERFLOW;break;}
        *needed=off+size;
        if(bytes<*needed){status=STATUS_BUFFER_TOO_SMALL;break;}
        PKEY_VALUE_FULL_INFORMATION info=buffer;
        info->TitleIndex=0;
        info->Type=v->type;info->NameLength=chars*2u;
        info->DataOffset=off;info->DataLength=size;
        if(chars)MultiByteToWideChar(CP_ACP,0,v->name,name,info->Name,chars);
        BYTE *target=(BYTE *)buffer+off;
        if(str&&data)MultiByteToWideChar(CP_ACP,0,(PCSTR)v->data,native_size,(PWSTR)target,data);
        else if(size)memcpy(target,v->data,size);
        status=STATUS_SUCCESS;
        break;
    }
    ReleaseSRWLockShared(&lock);
    return status;
}


static LONG resolve(HKEY *root,PCSTR path,char **full)
{
    View *v=*lookup(*root);
    PCSTR base=v?v->path:"";
    if(v)*root=v->root;
    if(*root!=HKEY_LOCAL_MACHINE && *root!=HKEY_CLASSES_ROOT)return ERROR_INVALID_HANDLE;
    if(!path || strpbrk(path,"\r\n[]"))return ERROR_INVALID_PARAMETER;
    size_t n=strlen(base)+strlen(path)+2;
    *full=malloc(n);
    if(!*full)return ERROR_NOT_ENOUGH_MEMORY;
    sprintf_s(*full,n,"%s%s%s",base,*base && *path?"\\":"",path);
    return 0;
}
LSTATUS WINAPI RegOpenKeyEx(HKEY root,PCSTR path,DWORD options,REGSAM access,HKEY *result)
{
    if(!result || options)return ERROR_INVALID_PARAMETER;
    *result=NULL;
    if(access&~KEY_READ)return ERROR_ACCESS_DENIED;
    View *v=calloc(1,sizeof(*v));
    if(!v)return ERROR_NOT_ENOUGH_MEMORY;
    AcquireSRWLockExclusive(&lock);
    LONG rc=resolve(&root,path,&v->path);
    if(!rc)rc=load(v,root,v->path);
    if(rc)discard(v);
    else {
        v->root=root;v->next=openKeys;openKeys=v;
        *result=v->handle=(HKEY)++serial;
    }
    ReleaseSRWLockExclusive(&lock);
    return rc;
}
LONG WINAPI ntvdm_shadow_reg_open_key(HKEY root,PCSTR path,HKEY *out)
{
    if(root==HKEY_LOCAL_MACHINE && path && !_stricmp(path,"HARDWARE\\DEVICEMAP\\SERIALCOMM")){
        if(out)*out=NULL;return ERROR_FILE_NOT_FOUND;
    }
    return RegOpenKeyEx(root,path,0,KEY_READ,out);
}
LONG WINAPI ntvdm_shadow_reg_enum_key(HKEY root,DWORD index,PSTR name,DWORD cap)
{
    char *path=NULL;
    AcquireSRWLockShared(&lock);
    LONG rc=resolve(&root,"",&path);
    if(!rc)rc=root==HKEY_CLASSES_ROOT?child(path,index,name,cap,NULL,NULL):ERROR_NO_MORE_ITEMS;
    ReleaseSRWLockShared(&lock);
    free(path);return rc;
}
static char *encode(char *out,const void *data,size_t n)
{
    const BYTE *p=data;
    static const char hex[]="0123456789ABCDEF";
    for(size_t i=0;i<n;i++){
        *out++=hex[p[i]>>4];
        *out++=hex[p[i]&15];
    }
    return out;
}

static BOOL shadow_build_persisted(char **output,DWORD *length)
{
    DWORD base=image.base_size;
    BOOL separate=base && image.contents[base-1]!='\n';
    size_t n=base+2*separate+sizeof(shadow_overlay_header)-1;
    for(View *k=image.keys;k;k=k->next){
        size_t section=2*(sizeof(classes)-1+strlen(k->path));
        n+=7+section;
        for(Value *v=k->values;v;v=v->next)
            n+=18+section+2*(strlen(v->name)+v->data_size);
    }
    if(n>65535){SetLastError(ERROR_FILE_TOO_LARGE);return FALSE;}
    char *buf=malloc(n+1);
    if(!buf){SetLastError(ERROR_NOT_ENOUGH_MEMORY);return FALSE;}
    if(base)memcpy(buf,image.contents,base);
    char *p=buf+base;
    if(separate){*p++='\r';*p++='\n';}
    memcpy(p,shadow_overlay_header,sizeof(shadow_overlay_header)-1);
    p+=sizeof(shadow_overlay_header)-1;
    for(View *k=image.keys;k;k=k->next){
        p+=sprintf_s(p,n+1-(p-buf),";K:%d:",k->deleted);
        char *section=p;
        p=encode(p,classes,sizeof(classes)-1);
        p=encode(p,k->path,strlen(k->path));
        size_t bytes=p-section;
        *p++='\r';*p++='\n';
        for(Value *v=k->values;v;v=v->next){
            p+=sprintf_s(p,n+1-(p-buf),";V:%d:%08lX:",v->deleted,v->type);
            memcpy(p,section,bytes);p+=bytes;*p++=':';
            p=encode(p,v->name,strlen(v->name));*p++=':';
            p=encode(p,v->data,v->data_size);
            *p++='\r';*p++='\n';
        }
    }
    *p=0;*output=buf;*length=(DWORD)(p-buf);
    return TRUE;
}

static LONG persist(void)
{
    WCHAR dest[MAX_PATH],tmp[MAX_PATH],dir[MAX_PATH];
    DWORD err=compat_product_path_w(L"system32\\NTVDM.REG",dest,MAX_PATH);
    if(err)return err;
    wcscpy_s(dir,MAX_PATH,dest);
    WCHAR *file=wcsrchr(dir,L'\\');
    if(!file)return ERROR_BAD_PATHNAME;
    *file=0;
    DWORD bytes;
    char *next;
    if(!shadow_build_persisted(&next,&bytes))return GetLastError();
    if(!GetTempFileNameW(dir,L"reg",0,tmp)){err=GetLastError();free(next);return err;}
    HANDLE f=CreateFileW(tmp,GENERIC_WRITE,0,NULL,TRUNCATE_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE)err=GetLastError();
    else{
        DWORD written;
        if(!WriteFile(f,next,bytes,&written,NULL))err=GetLastError();
        else if(written!=bytes)err=ERROR_WRITE_FAULT;
        else if(!FlushFileBuffers(f))err=GetLastError();
        if(!CloseHandle(f) && !err)err=GetLastError();
    }
    if(!err && !(image.contents?ReplaceFileW(dest,tmp,NULL,0,NULL,NULL):
        MoveFileExW(tmp,dest,MOVEFILE_WRITE_THROUGH)))err=GetLastError();
    if(err){DeleteFileW(tmp);free(next);}
    else{free(image.contents);image.contents=next;image.size=bytes;}
    return err;
}

static LONG modify(HKEY root,PCSTR sub,BOOL erase,PCSTR name,DWORD kind,const BYTE *data,DWORD bytes)
{
    if(bytes>65535 || (bytes && !data))return ERROR_INVALID_PARAMETER;
    HANDLE gate=enter_commit();
    if(!gate)return GetLastError();
    AcquireSRWLockExclusive(&lock);
    char *path=NULL;
    LONG rc=resolve(&root,sub,&path);
    if(!rc && root!=HKEY_CLASSES_ROOT)rc=ERROR_FILE_NOT_FOUND;
    shadow_image old=image;
    image=(shadow_image){0};
    if(!rc)rc=read_image();
    if(!rc && erase){
        View *test=calloc(1,sizeof(*test));
        rc=test?load(test,root,path):ERROR_NOT_ENOUGH_MEMORY;
        if(test)discard(test);
        char buf[2];
        if(!rc){
            rc=child(path,0,buf,sizeof(buf),NULL,NULL);
            if(rc==ERROR_NO_MORE_ITEMS)rc=0;
            else if(!rc || rc==ERROR_MORE_DATA)rc=ERROR_ACCESS_DENIED;
        }
    }
    if(!rc){
        View *k=ensure_key(path);
        if(!k)rc=ERROR_NOT_ENOUGH_MEMORY;
        else{
            k->deleted=erase;
            if(erase)while(k->values)put(k,k->values->name,0,NULL,0);
            if(name)rc=put(k,name,kind,data?data:(const BYTE *)"",bytes);
        }
    }
    /* Prepare updates for every matching open view before the atomic rename. */
    Value *prepared=NULL;
    for(View *v=openKeys;!rc && name && v;v=v->next){
        if(v->root!=root || _stricmp(path,v->path))continue;
        View pending={0};
        rc=put(&pending,name,kind,data?data:(const BYTE *)"",bytes);
        if(!rc){pending.values->next=prepared;prepared=pending.values;}
    }
    if(!rc)rc=persist();
    if(rc){
        while(prepared){Value *v=prepared;prepared=v->next;free(v);}
        release_image(&image);image=old;
    }else{
        release_image(&old);
        for(View *v=openKeys;prepared;v=v->next){
            if(v->root!=root || _stricmp(path,v->path))continue;
            Value **slot=&v->values;
            while(*slot && _stricmp((*slot)->name,name))slot=&(*slot)->next;
            Value *next=prepared->next;
            prepared->next=*slot?(*slot)->next:NULL;
            free(*slot);*slot=prepared;prepared=next;
        }
    }
    free(path);
    ReleaseSRWLockExclusive(&lock);
    ReleaseMutex(gate);CloseHandle(gate);return rc;
}
LONG WINAPI ntvdm_shadow_reg_create_key(HKEY h,PCSTR path,HKEY *out)
{
    LONG rc=ntvdm_shadow_reg_open_key(h,path,out);
    if(rc!=ERROR_FILE_NOT_FOUND)return rc;
    rc=modify(h,path,FALSE,NULL,0,NULL,0);
    return rc?rc:ntvdm_shadow_reg_open_key(h,path,out);
}
LONG WINAPI ntvdm_shadow_reg_delete_key(HKEY h,PCSTR path)
{
    return !path || !*path?ERROR_INVALID_PARAMETER:modify(h,path,TRUE,NULL,0,NULL,0);
}
LONG WINAPI ntvdm_shadow_reg_set_value_ex(HKEY h,PCSTR name,DWORD reserved,DWORD kind,const BYTE *p,DWORD n)
{
    return reserved?ERROR_INVALID_PARAMETER:modify(h,"",FALSE,name?name:"",kind,p,n);
}
LONG WINAPI ntvdm_shadow_reg_set_value(HKEY h,PCSTR path,DWORD kind,PCSTR data,DWORD n)
{
    return modify(h,path?path:"",FALSE,"",kind,(const BYTE *)data,n);
}
LONG WINAPI ntvdm_shadow_reg_query_value(HKEY h,PCSTR path,PSTR data,LONG *n)
{
    HKEY key=h;
    LONG rc=path && *path?ntvdm_shadow_reg_open_key(h,path,&key):0;
    if(rc)return rc;
    rc=RegQueryValueEx(key,"",NULL,NULL,(BYTE *)data,(DWORD *)n);
    if(key!=h)ntvdm_shadow_reg_close_key(key);
    return rc;
}
