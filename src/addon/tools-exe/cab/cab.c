/* Generic Cabinet chain utility. Native FDI/FCI own codecs and continuation.
 * Inputs are read-only. Output directories must be new. No installer policy. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <fdi.h>
#include <fci.h>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define MAX_CABS 64
#define MAX_FILES 8192
typedef struct {
    char name[256], disk[256];
    unsigned id, index, bytes;
} CAB;
typedef struct {
    char name[256];
    unsigned cabinet, size, packed_size, placed_index;
    USHORT date, time, attributes;
    BOOL extracted, placed;
    const char *replacement;
} MEMBER;
typedef struct {
    CAB cabinets[MAX_CABS];
    MEMBER members[MAX_FILES];
    unsigned cabinet_count, member_count;
    char input[MAX_PATH], output[MAX_PATH], files[MAX_PATH], temp[MAX_PATH];
    BOOL creating;
    MEMBER *adding;
} SET;
static unsigned u16(const BYTE *p) { return p[0] | ((unsigned)p[1] << 8); }
static unsigned u32(const BYTE *p) { return u16(p) | (u16(p + 2) << 16); }
static BOOL leaf(const char *s) {
    return *s && strcmp(s,".") && strcmp(s,"..") && !strpbrk(s,"\\/:|\t\r\n");
}
static BOOL join(char *out, const char *root, const char *name) {
    return sprintf_s(out, MAX_PATH, "%s\\%s", root, name) > 0;
}
static MEMBER *member(SET *s, const char *name) {
    unsigned i;
    for (i=0;i<s->member_count;i++) if (!_stricmp(s->members[i].name,name)) return &s->members[i];
    return NULL;
}
static BOOL string_at(const BYTE *b, size_t bytes, size_t *at, char *out, size_t capacity) {
    size_t end=*at;
    while(end<bytes && b[end])end++;
    if(end==bytes || end-*at>=capacity)return FALSE;
    memcpy(out,b+*at,end-*at);out[end-*at]=0;*at=end+1;return TRUE;
}
static BOOL inventory(SET *s, const char *first) {
    char name[256],path[MAX_PATH],next[256],discard[256];
    strcpy_s(name,sizeof(name),first);
    while (*name) {
        FILE *f=NULL; BYTE *b; long bytes; size_t at; unsigned i,flags,count;
        CAB *cab;
        if(s->cabinet_count==MAX_CABS || !leaf(name) || !join(path,s->input,name))return FALSE;
        if(fopen_s(&f,path,"rb"))return FALSE;
        fseek(f,0,SEEK_END);bytes=ftell(f);rewind(f);
        if(bytes<36 || bytes>128*1024*1024){fclose(f);return FALSE;}
        b=malloc((size_t)bytes);
        if(!b){fclose(f);return FALSE;}
        if(fread(b,1,(size_t)bytes,f)!=(size_t)bytes){free(b);fclose(f);return FALSE;}fclose(f);
        if(memcmp(b,"MSCF",4) || u32(b+8)!=(unsigned)bytes){free(b);return FALSE;}
        flags=u16(b+30);count=u16(b+28);at=36;next[0]=0;
        if(flags&4){free(b);return FALSE;} /* Reserved/custom Cabinet headers are outside this prototype. */
        cab=&s->cabinets[s->cabinet_count];
        strcpy_s(cab->name,sizeof(cab->name),name);cab->id=u16(b+32);cab->index=u16(b+34);cab->bytes=(unsigned)bytes;
        if(s->cabinet_count && (cab->id!=s->cabinets[0].id || cab->index!=s->cabinets[0].index+s->cabinet_count)){free(b);return FALSE;}
        if(flags&1)for(i=0;i<2;i++)if(!string_at(b,bytes,&at,discard,sizeof(discard))){free(b);return FALSE;}
        if(flags&2) {
            if(!string_at(b,bytes,&at,next,sizeof(next)) || !string_at(b,bytes,&at,discard,sizeof(discard))){free(b);return FALSE;}
        }
        sprintf_s(cab->disk,sizeof(cab->disk),"Disk %u",cab->index+1);
        at=u32(b+16);
        for(i=0;i<count;i++) {
            unsigned size,folder;USHORT date,time,attributes;char file[256];MEMBER *m;
            if(at+16>(size_t)bytes){free(b);return FALSE;}
            size=u32(b+at);folder=u16(b+at+8);date=(USHORT)u16(b+at+10);
            time=(USHORT)u16(b+at+12);attributes=(USHORT)u16(b+at+14);at+=16;
            if(!string_at(b,bytes,&at,file,sizeof(file)) || !leaf(file)){free(b);return FALSE;}
            if(folder==0xfffd || folder==0xffff)continue; /* Started in an earlier cabinet. */
            if(s->member_count==MAX_FILES || member(s,file)){free(b);return FALSE;}
            m=&s->members[s->member_count++];strcpy_s(m->name,sizeof(m->name),file);
            m->size=size;m->cabinet=s->cabinet_count;m->date=date;m->time=time;m->attributes=attributes;
        }
        fprintf(stderr,"INPUT %s index=%u files=%u\n",cab->name,cab->index,count);
        s->cabinet_count++;strcpy_s(name,sizeof(name),next);free(b);
    }
    return s->cabinet_count != 0;
}
static void * DIAMONDAPI allocate(ULONG size) { return malloc(size); }
static void DIAMONDAPI release(void *p) { free(p); }
static INT_PTR DIAMONDAPI fd_open(char *path,int flags,int mode) { int f=-1;_sopen_s(&f,path,flags|_O_BINARY,_SH_DENYNO,mode);return f; }
static UINT DIAMONDAPI fd_read(INT_PTR f,void *p,UINT n) { return _read((int)f,p,n); }
static UINT DIAMONDAPI fd_write(INT_PTR f,void *p,UINT n) { return _write((int)f,p,n); }
static int DIAMONDAPI fd_close(INT_PTR f) { return _close((int)f); }
static long DIAMONDAPI fd_seek(INT_PTR f,long off,int whence) { return _lseek((int)f,off,whence); }
static FNFDINOTIFY(notify) {
    SET *s=pfdin->pv;char path[MAX_PATH];MEMBER *m;
    switch(fdint) {
    case fdintCOPY_FILE:
        m=member(s,pfdin->psz1);
        if(!m || m->extracted)return 0;
        if(!join(path,s->files,m->name))return -1;
        return fd_open(path,_O_CREAT|_O_EXCL|_O_WRONLY,_S_IREAD|_S_IWRITE);
    case fdintCLOSE_FILE_INFO:
        m=member(s,pfdin->psz1);
        if(!m || _filelength((int)pfdin->hf)!=(long)m->size){fd_close(pfdin->hf);return FALSE;}
        if(fd_close(pfdin->hf))return FALSE;
        m->extracted=TRUE;return TRUE;
    case fdintNEXT_CABINET:
        return pfdin->fdie==FDIERROR_NONE ? 0 : -1;
    case fdintPARTIAL_FILE:
        fprintf(stderr,"PARTIAL %s (predecessor supplies initial bytes)\n",pfdin->psz1);return 0;
    default:return 0;
    }
}
static BOOL extract(SET *s) {
    ERF error={0};unsigned i;char prefix[MAX_PATH];BOOL ok=TRUE;
    HFDI fdi=FDICreate(allocate,release,fd_open,fd_read,fd_write,fd_close,fd_seek,cpuUNKNOWN,&error);
    if(!fdi)return FALSE;
    if(sprintf_s(prefix,sizeof(prefix),"%s\\",s->input)<0){FDIDestroy(fdi);return FALSE;}
    for(i=0;i<s->cabinet_count && ok;i++)
        ok=FDICopy(fdi,s->cabinets[i].name,prefix,0,notify,NULL,s);
    if(!ok)fprintf(stderr,"FDI error %d/%d\n",error.erfOper,error.erfType);
    for(i=0;i<s->member_count;i++)if(!s->members[i].extracted){fprintf(stderr,"Missing %s\n",s->members[i].name);ok=FALSE;}
    FDIDestroy(fdi);return ok;
}
static FNFCIOPEN(fc_open) {(void)pv;INT_PTR f=fd_open(pszFile,oflag,pmode);if(f==-1)*err=errno;return f;}
static FNFCIREAD(fc_read) {(void)pv;UINT n=fd_read(hf,memory,cb);if(n==(UINT)-1)*err=errno;return n;}
static FNFCIWRITE(fc_write) {(void)pv;UINT n=fd_write(hf,memory,cb);if(n==(UINT)-1)*err=errno;return n;}
static FNFCICLOSE(fc_close) {(void)pv;int n=fd_close(hf);if(n)*err=errno;return n;}
static FNFCISEEK(fc_seek) {(void)pv;long n=fd_seek(hf,dist,seektype);if(n==-1)*err=errno;return n;}
static FNFCIDELETE(fc_delete) {(void)pv;int n=remove(pszFile);if(n)*err=errno;return n;}
static FNFCIGETTEMPFILE(fc_temp) {
    SET *s=pv;char path[MAX_PATH];
    if(!GetTempFileNameA(s->temp,"cab",0,path))return FALSE;
    if(strlen(path)+1>(size_t)cbTempName){DeleteFileA(path);return FALSE;}
    strcpy_s(pszTempName,cbTempName,path);return DeleteFileA(path);
}
static FNFCIFILEPLACED(fc_placed) {
    SET *s=pv;MEMBER *m=member(s,pszFile);(void)cbFile;
    if(!m)return -1;
    if(fContinuation)return m->placed?0:-1;
    if(m->placed)return -1;
    m->placed_index=(unsigned)pccab->iCab-s->cabinets[0].index;
    m->placed=TRUE;return 0;
}
static FNFCISTATUS(fc_status) {(void)cb1;(void)pv;return typeStatus==statusCabinet?(long)cb2:0;}
static FNFCIGETNEXTCABINET(fc_next) {
    SET *s=pv;unsigned i=(unsigned)pccab->iCab-s->cabinets[0].index;(void)cbPrevCab;
    if(i>=s->cabinet_count)return FALSE;
    pccab->cb=(!s->creating && i+1==s->cabinet_count)?0x7fffffff:s->cabinets[i].bytes;
    strcpy_s(pccab->szCab,sizeof(pccab->szCab),s->cabinets[i].name);
    strcpy_s(pccab->szDisk,sizeof(pccab->szDisk),s->cabinets[i].disk);return TRUE;
}
static FNFCIGETOPENINFO(fc_info) {
    SET *s=pv;INT_PTR file;long size;
    *pdate=s->adding->date;*ptime=s->adding->time;*pattribs=s->adding->attributes;
    file=fc_open(pszName,_O_RDONLY,_S_IREAD,err,pv);
    if(file==-1)return -1;
    size=_filelength((int)file);
    if(size<0){*err=errno;fd_close(file);return -1;}
    s->adding->packed_size=(unsigned)size;return file;
}
static BOOL pack(SET *s) {
    CCAB cc={0};ERF error={0};HFCI fci;unsigned i;BOOL ok=TRUE;char path[MAX_PATH];
    cc.cb=(!s->creating && s->cabinet_count==1)?0x7fffffff:s->cabinets[0].bytes;
    cc.cbFolderThresh=0x7fffffff;cc.setID=(USHORT)s->cabinets[0].id;
    cc.iCab=s->cabinets[0].index;
    strcpy_s(cc.szCab,sizeof(cc.szCab),s->cabinets[0].name);
    strcpy_s(cc.szDisk,sizeof(cc.szDisk),s->cabinets[0].disk);
    sprintf_s(cc.szCabPath,sizeof(cc.szCabPath),"%s\\",s->output);
    fci=FCICreate(&error,fc_placed,allocate,release,fc_open,fc_read,fc_write,fc_close,fc_seek,fc_delete,fc_temp,&cc,s);
    if(!fci)return FALSE;
    for(i=0;i<s->member_count && ok;i++) {
        s->adding=&s->members[i];
        if(s->adding->replacement){
            if(strlen(s->adding->replacement)>=sizeof(path)){ok=FALSE;break;}
            strcpy_s(path,sizeof(path),s->adding->replacement);
        }
        else if(!join(path,s->files,s->adding->name)){ok=FALSE;break;}
        ok=FCIAddFile(fci,path,s->adding->name,FALSE,fc_next,fc_status,fc_info,tcompTYPE_MSZIP);
    }
    if(ok)ok=FCIFlushCabinet(fci,FALSE,fc_next,fc_status);
    if(!ok)fprintf(stderr,"FCI error %d/%d\n",error.erfOper,error.erfType);
    FCIDestroy(fci);return ok;
}

/* TSV fields: cabinet, member, bytes, original cabinet, zero-based cabinet
 * index, original index, replaced (0/1). Consumer-specific catalogs are external. */
static BOOL report(SET *s, FILE *out, BOOL packed) {
    unsigned i;
    for(i=0;i<s->member_count;i++) {
        MEMBER *m=&s->members[i];
        unsigned at=packed?m->placed_index:m->cabinet;
        if(at>=s->cabinet_count || (packed&&!m->placed))return FALSE;
        if(fprintf(out,"%s\t%s\t%u\t%s\t%u\t%u\t%u\n",
            s->cabinets[at].name,m->name,packed?m->packed_size:m->size,
            s->cabinets[m->cabinet].name,s->cabinets[at].index,
            s->cabinets[m->cabinet].index,m->replacement?1:0)<0)return FALSE;
    }
    return fflush(out)==0;
}
static BOOL source_directory(SET *s,const char *path,const char *prefix,unsigned capacity) {
    WIN32_FIND_DATAA data;HANDLE find;char pattern[MAX_PATH];unsigned i;DWORD length;
    FILETIME local;BOOL ok=TRUE;
    if(!leaf(prefix) || strlen(prefix)>200)return FALSE;
    length=GetFullPathNameA(path,MAX_PATH,s->files,NULL);
    if(!length || length>=MAX_PATH || !join(pattern,s->files,"*"))return FALSE;
    s->creating=TRUE;s->cabinet_count=MAX_CABS;
    for(i=0;i<MAX_CABS;i++) {
        CAB *cab=&s->cabinets[i];cab->id=1;cab->index=i;cab->bytes=capacity;
        sprintf_s(cab->name,sizeof(cab->name),"%s%02u.cab",prefix,i+1);
        sprintf_s(cab->disk,sizeof(cab->disk),"Disk %u",i+1);
    }
    find=FindFirstFileA(pattern,&data);if(find==INVALID_HANDLE_VALUE)return FALSE;
    do {
        MEMBER *m;
        if(!strcmp(data.cFileName,".")||!strcmp(data.cFileName,".."))continue;
        if((data.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) ||
            data.nFileSizeHigh || data.nFileSizeLow>0x7fffffff ||
            !leaf(data.cFileName) || s->member_count==MAX_FILES){ok=FALSE;break;}
        m=&s->members[s->member_count++];strcpy_s(m->name,sizeof(m->name),data.cFileName);
        m->size=data.nFileSizeLow;m->attributes=(USHORT)(data.dwFileAttributes&0x27);
        if(!FileTimeToLocalFileTime(&data.ftLastWriteTime,&local) ||
            !FileTimeToDosDateTime(&local,&m->date,&m->time)){ok=FALSE;break;}
    }while(FindNextFileA(find,&data));
    if(ok && GetLastError()!=ERROR_NO_MORE_FILES)ok=FALSE;
    FindClose(find);return ok && s->member_count!=0;
}
static void usage(void) {
    fputs("Usage:\n"
          "  cab list FIRST.CAB\n"
          "  cab extract FIRST.CAB NEW-DIRECTORY\n"
          "  cab repack FIRST.CAB NEW-DIRECTORY [--replace MEMBER FILE]...\n"
          "  cab pack FLAT-DIRECTORY NEW-DIRECTORY [--prefix NAME] [--cab-size BYTES]\n"
          "Output: files/ for extraction; CAB files and members.tsv for packing.\n"
          "Repack retains the original chain names/capacities (last CAB may grow).\n"
          "Pack uses NAME01.cab onward (default data, 1474560 bytes, at most 64 CABs).\n",stderr);
}
int main(int argc,char **argv) {
    SET *s;char first[MAX_PATH],*slash;FILE *manifest=NULL;int i,result=1;
    BOOL ok=FALSE,listing,extracting,repacking,creating;DWORD length;
    const char *prefix="data";unsigned capacity=1474560;
    if(argc<3){usage();return 64;}
    listing=!strcmp(argv[1],"list");extracting=!strcmp(argv[1],"extract");
    repacking=!strcmp(argv[1],"repack");creating=!strcmp(argv[1],"pack");
    if((listing&&argc!=3)||(extracting&&argc!=4)||
       ((repacking||creating)&&argc<4)||(!listing&&!extracting&&!repacking&&!creating)){
        usage();return 64;
    }
    s=calloc(1,sizeof(*s));if(!s)return 1;
    if(creating) {
        for(i=4;i<argc;i+=2) {
            char *end;unsigned long value;
            if(i+1==argc){result=64;goto done;}
            if(!strcmp(argv[i],"--prefix"))prefix=argv[i+1];
            else if(!strcmp(argv[i],"--cab-size")) {
                errno=0;value=strtoul(argv[i+1],&end,10);
                if(errno||*end||value<65536||value>0x7fffffff){result=64;goto done;}
                capacity=(unsigned)value;
            }else{result=64;goto done;}
        }
        if(!source_directory(s,argv[2],prefix,capacity))goto done;
    }else{
        length=GetFullPathNameA(argv[2],MAX_PATH,first,NULL);
        if(!length||length>=MAX_PATH||!(slash=strrchr(first,'\\'))){result=2;goto done;}
        *slash=0;strcpy_s(s->input,sizeof(s->input),first);
        if(!inventory(s,slash+1))goto done;
        if(listing){ok=report(s,stdout,FALSE);goto done;}
        if(repacking)for(i=4;i<argc;i+=3) {
            MEMBER *m;
            if(i+2>=argc||strcmp(argv[i],"--replace")){result=64;goto done;}
            m=member(s,argv[i+1]);
            if(!m||m->replacement||strlen(argv[i+2])>=MAX_PATH){result=2;goto done;}
            m->replacement=argv[i+2];
        }
    }
    length=GetFullPathNameA(argv[3],MAX_PATH,s->output,NULL);
    if(!length||length>=MAX_PATH||!CreateDirectoryA(s->output,NULL)){result=2;goto done;}
    if(!join(s->temp,s->output,"temp")||!CreateDirectoryA(s->temp,NULL))goto done;
    if(!creating){
        if(!join(s->files,s->output,"files")||!CreateDirectoryA(s->files,NULL)||!extract(s))goto done;
    }
    if(extracting){ok=TRUE;goto done;}
    if(!pack(s))goto done;
    if(!join(first,s->output,"members.tsv")||fopen_s(&manifest,first,"wb"))goto done;
    ok=report(s,manifest,TRUE);
    if(fclose(manifest))ok=FALSE;
    manifest=NULL;
 done:
    if(manifest)fclose(manifest);
    if(!listing)fprintf(stderr,"%s cabinets=%u members=%u\n",ok?"PASS":"FAIL",s->cabinet_count,s->member_count);
    if(result==64)usage();
    free(s);return ok?0:result;
}
