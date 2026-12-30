#include "storage_stream.h"
#include <stdlib.h>
#include <wchar.h>

/* Each storage test process owns a named and an anonymous medium. A
 * reader sees a writer's new end position only after flush or close. */
typedef struct {
    WCHAR name[MAX_PATH];
    BYTE data[1024*1024+7];
    size_t length;
} medium;
typedef struct {
    medium *disk;
    size_t position, length;
    BOOL writer, exclusive;
} cursor;
static medium named, scratch;
static cursor slots[4];

static FILE *allocate(medium *disk,BOOL writer,BOOL exclusive)
{
    cursor *idle=NULL;
    for(size_t i=0;i<ARRAYSIZE(slots);i++){
        if(!slots[i].disk)idle=&slots[i];
        if(slots[i].disk==disk && (exclusive || slots[i].exclusive))return NULL;
    }
    if(!idle)abort();
    *idle=(cursor){disk,0,disk->length,writer,exclusive};
    return (FILE *)idle;
}

FILE *unit_tmpfile(void)
{
    scratch.length=0;
    return allocate(&scratch,TRUE,TRUE);
}

FILE *unit_wfopen(PCWSTR name,PCWSTR mode)
{
    BOOL writing=*mode==L'w' || *mode==L'a';
    if(!writing && wcscmp(name,named.name))return NULL;
    if(writing){
        wcscpy_s(named.name,MAX_PATH,name);
        if(*mode==L'w')named.length=0;
    }
    FILE *file=allocate(&named,writing,FALSE);
    if(file && *mode==L'a')((cursor *)file)->position=named.length;
    return file;
}

FILE *unit_fopen(const char *name,const char *mode)
{
    WCHAR wide[MAX_PATH],flags[8];
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,name,-1,wide,MAX_PATH) ||
       !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,mode,-1,flags,8))return NULL;
    return unit_wfopen(wide,flags);
}

HANDLE unit_open_stream(PCWSTR path,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES sa,
                        DWORD mode,DWORD flags,HANDLE tmpl)
{
    if(sa || mode!=OPEN_EXISTING || flags!=FILE_ATTRIBUTE_NORMAL || tmpl)abort();
    if(wcscmp(path,named.name))return INVALID_HANDLE_VALUE;
    BOOL write=(access&GENERIC_WRITE)!=0;
    if(!(access&GENERIC_READ) || share!=(write?0:FILE_SHARE_READ))abort();
    FILE *f=allocate(&named,write,!share);
    return f?f:INVALID_HANDLE_VALUE;
}
int unit_fd(intptr_t handle,int flags)
{
    (void)flags;
    return (int)((cursor *)handle-slots);
}
FILE *unit_fdopen(int fd,const char *mode)
{
    if(fd<0 || (size_t)fd>=ARRAYSIZE(slots) || strcmp(mode,slots[fd].writer?"rb+":"rb"))abort();
    return (FILE *)&slots[fd];
}

int unit_remove_wide(PCWSTR name)
{
    if(wcscmp(name,named.name))return -1;
    for(size_t i=0;i<ARRAYSIZE(slots);i++)if(slots[i].disk==&named)return -1;
    named.name[0]=0;
    return 0;
}
int unit_remove_name(const char *name)
{
    WCHAR wide[MAX_PATH];
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,name,-1,wide,MAX_PATH))return -1;
    return unit_remove_wide(wide);
}
int unit_flush(FILE *file)
{
    cursor *c=(cursor *)file;
    if(!c->disk)abort();
    if(c->writer)c->disk->length=c->length;
    return 0;
}
int unit_fclose(FILE *file)
{
    unit_flush(file);
    ((cursor *)file)->disk=NULL;
    return 0;
}
int unit_ferror(FILE *file){return !((cursor *)file)->disk;}
int unit_seek(FILE *file,__int64 offset,int origin)
{
    cursor *c=(cursor *)file;
    __int64 base=origin==SEEK_SET?0:origin==SEEK_END?(__int64)c->length:(__int64)c->position;
    if(offset < -base || offset > (__int64)sizeof(c->disk->data)-base)return -1;
    c->position=(size_t)(base+offset);
    return 0;
}
__int64 unit_tell(FILE *file){return (__int64)((cursor *)file)->position;}
size_t unit_fread(void *data,size_t size,size_t count,FILE *file)
{
    cursor *c=(cursor *)file;
    if(!size || c->position>=c->length)return 0;
    size_t available=(c->length-c->position)/size;
    if(count>available)count=available;
    memcpy(data,c->disk->data+c->position,count*size);
    c->position+=count*size;
    return count;
}
int unit_fgetc(FILE *file)
{
    BYTE b;
    return unit_fread(&b,1,1,file)?b:EOF;
}
size_t unit_fwrite(const void *data,size_t size,size_t count,FILE *file)
{
    cursor *c=(cursor *)file;
    if(!c->writer || !size || count>(sizeof(c->disk->data)-c->position)/size)return 0;
    memcpy(c->disk->data+c->position,data,count*size);
    c->position+=count*size;
    if(c->position>c->length)c->length=c->position;
    return count;
}
