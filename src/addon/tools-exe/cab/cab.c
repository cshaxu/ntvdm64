/* Generic Cabinet chain utility. Native FDI/FCI own codecs and continuation.
 * Inputs are read-only. Output directories must be new. No installer policy. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincrypt.h>
#include <fdi.h>
#include <fci.h>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "compat/runtime/storage_interface.h"
#include "lib/base/text_interface.h"

#define CAB_MAX_BYTES (128u * 1024u * 1024u)

#define MAX_CABS 128
#define PACK_CABS 64
#define MAX_FILES 8192
typedef struct {
    char name[256], disk[256];
    unsigned id, index, bytes, flags, folders;
} CAB;
typedef struct {
    char name[256];
    unsigned cabinet, size, packed_size, placed_index;
    USHORT date, time, attributes;
    BOOL extracted, placed, save;
    const char *replacement;
} MEMBER;
typedef struct {
    CAB cabinets[MAX_CABS];
    MEMBER members[MAX_FILES];
    unsigned cabinet_count, member_count;
    char input[MAX_PATH], output[MAX_PATH], files[MAX_PATH], temp[MAX_PATH];
    BOOL creating, changed_only;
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
    for (i=0;i<s->member_count;i++) if (lib_base_text_ascii_equal(s->members[i].name,name)) return &s->members[i];
    return NULL;
}
static BOOL string_at(const BYTE *b, size_t bytes, size_t *at, char *out, size_t capacity) {
    size_t end=*at;
    while(end<bytes && b[end])end++;
    if(end==bytes || end-*at>=capacity)return FALSE;
    memcpy(out,b+*at,end-*at);out[end-*at]=0;*at=end+1;return TRUE;
}
/* Some media also use .CAB for a signed Windows catalog (CTL).
 * Identify the container and inner content type, never just its name. */
static BOOL catalog_data(BYTE *data, DWORD size) {
    CRYPT_DATA_BLOB input={size,data};
    HCRYPTMSG message=NULL;
    char oid[64];
    DWORD length=sizeof(oid);
    BOOL catalog;
    if(!CryptQueryObject(CERT_QUERY_OBJECT_BLOB,&input,CERT_QUERY_CONTENT_FLAG_PKCS7_SIGNED,
        CERT_QUERY_FORMAT_FLAG_BINARY,0,NULL,NULL,NULL,NULL,&message,NULL))return FALSE;
    catalog=CryptMsgGetParam(message,CMSG_INNER_CONTENT_TYPE_PARAM,0,oid,&length) &&
        length==sizeof(szOID_CTL) && !memcmp(oid,szOID_CTL,length);
    CryptMsgClose(message);
    return catalog;
}
static BOOL inventory(SET *s, const char *first, FILE *scan) {
    char name[256],path[MAX_PATH],next[256],discard[256];
    strcpy_s(name,sizeof(name),first);
    while (*name) {
        BYTE *b; DWORD bytes; size_t at; unsigned i,flags,count;
        CAB *cab;
        if(s->cabinet_count==MAX_CABS || !leaf(name) || !join(path,s->input,name))return FALSE;
        if(!compat_runtime_win32_read_all_a(path,CAB_MAX_BYTES,&b,&bytes))return FALSE;
        if(bytes<36){lib_release(b);return FALSE;}
        if(memcmp(b,"MSCF",4)) {
            BOOL catalog=scan && catalog_data(b,(DWORD)bytes);
            lib_release(b);return catalog;
        }
        if(u32(b+8)!=(unsigned)bytes){lib_release(b);return FALSE;}
        flags=u16(b+30);count=u16(b+28);at=36;next[0]=0;
        if(flags&4) {
            if(!scan || bytes<40 || (at=40+u16(b+36))>(size_t)bytes){lib_release(b);return FALSE;}
        }
        cab=&s->cabinets[s->cabinet_count];
        strcpy_s(cab->name,sizeof(cab->name),name);cab->id=u16(b+32);cab->index=u16(b+34);cab->bytes=(unsigned)bytes;
        cab->flags=flags;cab->folders=u16(b+26);
        if(s->cabinet_count && (cab->id!=s->cabinets[0].id || cab->index!=s->cabinets[0].index+s->cabinet_count)){lib_release(b);return FALSE;}
        if(flags&1)for(i=0;i<2;i++)if(!string_at(b,bytes,&at,discard,sizeof(discard))){lib_release(b);return FALSE;}
        if(flags&2) {
            if(!string_at(b,bytes,&at,next,sizeof(next)) || !string_at(b,bytes,&at,discard,sizeof(discard))){lib_release(b);return FALSE;}
        }
        if(scan && fprintf(scan,"cabinet\t%s\t%u\t%u\t%s\n",name,cab->id,cab->index,next)<0){lib_release(b);return FALSE;}
        sprintf_s(cab->disk,sizeof(cab->disk),"Disk %u",cab->index+1);
        at=u32(b+16);
        for(i=0;i<count;i++) {
            unsigned size,folder;USHORT date,time,attributes;char file[256];MEMBER *m;
            if(at+16>(size_t)bytes){lib_release(b);return FALSE;}
            size=u32(b+at);folder=u16(b+at+8);date=(USHORT)u16(b+at+10);
            time=(USHORT)u16(b+at+12);attributes=(USHORT)u16(b+at+14);at+=16;
            if(!string_at(b,bytes,&at,file,sizeof(file)) || (!scan && !leaf(file))){lib_release(b);return FALSE;}
            if(folder==0xfffd || folder==0xffff)continue; /* Started in an earlier cabinet. */
            if(scan) {
                if(strpbrk(file,"\t\r\n") || fprintf(scan,"member\t%s\t%s\t%u\n",name,file,size)<0){lib_release(b);return FALSE;}
                continue;
            }
            if(s->member_count==MAX_FILES || member(s,file)){lib_release(b);return FALSE;}
            m=&s->members[s->member_count++];strcpy_s(m->name,sizeof(m->name),file);
            m->size=size;m->cabinet=s->cabinet_count;m->date=date;m->time=time;m->attributes=attributes;
        }
        if(scan){lib_release(b);return TRUE;}
        fprintf(stderr,"INPUT %s index=%u files=%u\n",cab->name,cab->index,count);
        s->cabinet_count++;strcpy_s(name,sizeof(name),next);lib_release(b);
    }
    return s->cabinet_count != 0;
}
static void * DIAMONDAPI allocate(ULONG size) { return malloc(size); }
static void DIAMONDAPI release(void *p) { free(p); }
static INT_PTR DIAMONDAPI fd_open(char *path,int flags,int mode) { int f=-1;_sopen_s(&f,path,flags|_O_BINARY,_SH_DENYNO,mode);return f; }
static UINT DIAMONDAPI fd_read(INT_PTR f,void *p,UINT n) { return _read((int)f,p,n); }
/* FDICopy delivers one output at a time, including across cabinet boundaries.
 * For untouched members validate the decoded length without creating a file. */
#define COUNT_ONLY ((INT_PTR)-2)
static __declspec(thread) ULONGLONG decoded;
static UINT DIAMONDAPI fd_write(INT_PTR f,void *p,UINT n) {
    if(f==COUNT_ONLY){decoded+=n;return n;}
    return _write((int)f,p,n);
}
static int DIAMONDAPI fd_close(INT_PTR f) { return f==COUNT_ONLY?0:_close((int)f); }
static long DIAMONDAPI fd_seek(INT_PTR f,long off,int whence) { return _lseek((int)f,off,whence); }
static FNFDINOTIFY(notify) {
    SET *s=pfdin->pv;char path[MAX_PATH];MEMBER *m;
    switch(fdint) {
    case fdintCOPY_FILE:
        m=member(s,pfdin->psz1);
        if(!m || m->extracted)return 0;
        if(!m->save){decoded=0;return COUNT_ONLY;}
        if(!join(path,s->files,m->name))return -1;
        return fd_open(path,_O_CREAT|_O_EXCL|_O_WRONLY,_S_IREAD|_S_IWRITE);
    case fdintCLOSE_FILE_INFO:
        m=member(s,pfdin->psz1);
        if(!m || (pfdin->hf==COUNT_ONLY ? decoded!=m->size : _filelength((int)pfdin->hf)!=(long)m->size)){fd_close(pfdin->hf);return FALSE;}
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

/* Local replacement adds one FCI-produced folder. Existing CFDATA bytes,
 * including compression history and split blocks, are copied unchanged.
 * First/last folders retain their continuation roles. MS-CAB sections2.1-2.4. */
typedef struct { unsigned at, length, folder; MEMBER *member; } FILE_ROW;
static void put16(BYTE *p,unsigned n) { p[0]=(BYTE)n;p[1]=(BYTE)(n>>8); }
static void put32(BYTE *p,unsigned n) { put16(p,n);put16(p+2,n>>16); }
static BYTE *read_blob(const char *path,unsigned *size) {
    DWORD count;
    BYTE *b;
    if(!compat_runtime_win32_read_all_a(path,CAB_MAX_BYTES,&b,&count))return NULL;
    *size=count;
    return b;
}
static BOOL same_file(const char *a,const char *b,BOOL *same) {
    unsigned na,nb;BYTE *ba=read_blob(a,&na),*bb=read_blob(b,&nb);
    BOOL ok=ba && bb;
    *same=ok && na==nb && !memcmp(ba,bb,na);lib_release(ba);lib_release(bb);return ok;
}
static BOOL local_cabinet(SET *s,unsigned ci,SET *patch) {
    BYTE *b=NULL,*p=NULL,*out=NULL;FILE_ROW *rows=NULL;
    unsigned bytes,pbytes,flags,folders,count,folder_at,files_at,files_end;size_t at;
    unsigned i,j,insert,removed=0,removed_bytes=0,added_bytes=0,data_at,pos,pdata=0,psize=0;
    unsigned inserted=patch->member_count?1:0,files_new,cabinet_new;BOOL ok=FALSE;
    char path[MAX_PATH],name[256],discard[256];
    if(!join(path,s->input,s->cabinets[ci].name) || !(b=read_blob(path,&bytes)))goto done;
    if(bytes<36 || memcmp(b,"MSCF",4) || u32(b+8)!=bytes)goto done;
    flags=u16(b+30);folders=u16(b+26);count=u16(b+28);at=36;
    if((flags&~3) || !folders || folders>=0xfffc || count>MAX_FILES)goto done;
    for(i=1;i<=2;i++)if(flags&i)
        for(j=0;j<2;j++)if(!string_at(b,bytes,&at,discard,sizeof(discard)))goto done;
    folder_at=(unsigned)at;files_at=u32(b+16);
    if(at+folders*8>bytes || files_at<at+folders*8 || files_at>bytes)goto done;
    rows=calloc(count?count:1,sizeof(*rows));if(!rows)goto done;
    at=files_at;
    for(i=0;i<count;i++) {
        FILE_ROW *r=&rows[i];unsigned raw;
        r->at=(unsigned)at;if(at>bytes || bytes-at<16)goto done;
        raw=u16(b+at+8);at+=16;
        if(!string_at(b,bytes,&at,name,sizeof(name)))goto done;
        r->length=(unsigned)at-r->at;r->member=member(s,name);
        if(!r->member)goto done;
        if(raw>=0xfffd) {
            if(r->member->replacement){fprintf(stderr,"Replacement spans cabinets: %s\n",name);goto done;}
            r->folder=(raw==0xfffe)?folders-1:0;
        }else {if(raw>=folders)goto done;r->folder=raw;}
        if(r->member->replacement){removed++;removed_bytes+=r->length;}
    }
    files_end=(unsigned)at;
    /* A through-folder can lose a member record, but cannot accept a new folder. */
    if(inserted && (flags&3)==3 && folders==1)goto done;
    insert=inserted && (flags&2)?folders-1:folders;
    for(i=0;i<folders;i++) {
        unsigned off=u32(b+folder_at+i*8),blocks=u16(b+folder_at+i*8+4);
        if(off<files_end || off>bytes)goto done;
        for(j=0;j<blocks;j++) {
            if(bytes-off<8 || u16(b+off+4)>bytes-off-8)goto done;
            off+=8+u16(b+off+4);
        }
    }
    if(inserted) {
        unsigned patch_files;
        if(!join(path,patch->output,patch->cabinets[0].name) || !(p=read_blob(path,&pbytes)))goto done;
        if(pbytes<44 || memcmp(p,"MSCF",4) || u32(p+8)!=pbytes ||
           u16(p+30) || u16(p+26)!=1 || u16(p+28)!=patch->member_count)goto done;
        patch_files=u32(p+16);pdata=u32(p+36);
        if(patch_files<44 || pdata<patch_files || pdata>pbytes)goto done;
        added_bytes=pdata-patch_files;psize=pbytes-pdata;
    }
    files_new=files_end-removed_bytes+8*inserted+added_bytes;
    data_at=bytes-files_end+files_new;
    cabinet_new=data_at+psize;
    if(cabinet_new>128*1024*1024 || count-removed+patch->member_count>0xffff)goto done;
    out=malloc(cabinet_new);if(!out)goto done;
    memcpy(out,b,folder_at+insert*8);
    if(inserted)memcpy(out+folder_at+insert*8,p+36,8);
    memcpy(out+folder_at+(insert+inserted)*8,b+folder_at+insert*8,files_at-folder_at-insert*8);
    put32(out+8,cabinet_new);put32(out+16,files_at+8*inserted);
    put16(out+26,folders+inserted);put16(out+28,count-removed+patch->member_count);
    for(i=0;i<folders+inserted;i++) {
        unsigned off=folder_at+i*8;
        put32(out+off,inserted && i==insert?data_at:u32(out+off)-files_end+files_new);
    }
    /* Keep CFFILE order by unchanged folder. Ordinary indices shift around
     * the independent replacement folder; continuation sentinels stay intact. */
    pos=files_at+8*inserted;
    for(j=0;j<folders+inserted;j++) {
        if(inserted && j==insert) {
            at=u32(p+16);
            for(i=0;i<patch->member_count;i++) {
                unsigned begin=(unsigned)at;
                if(at>pdata || pdata-at<16)goto done;at+=16;
                if(!string_at(p,pdata,&at,name,sizeof(name)) || pos>files_new || at-begin>files_new-pos)goto done;
                memcpy(out+pos,p+begin,at-begin);put16(out+pos+8,insert);pos+=(unsigned)at-begin;
            }
        }else for(i=0;i<count;i++) {
            FILE_ROW *r=&rows[i];unsigned folder=r->folder+(inserted && r->folder>=insert);
            if(folder!=j || r->member->replacement)continue;
            if(pos>files_new || r->length>files_new-pos)goto done;
            memcpy(out+pos,b+r->at,r->length);
            if(u16(b+r->at+8)<0xfffd)put16(out+pos+8,folder);
            pos+=r->length;
        }
    }
    if(pos!=files_new)goto done;
    memcpy(out+files_new,b+files_end,bytes-files_end);
    if(inserted)memcpy(out+data_at,p+pdata,psize);
    ok=join(path,s->output,s->cabinets[ci].name) && compat_runtime_win32_write_all_a(path,out,cabinet_new);
done:
    free(rows);free(out);lib_release(p);lib_release(b);return ok;
}
static BOOL local_boundary(const CAB *cab) {
    return (cab->flags&3)!=3 || cab->folders>1;
}
static BOOL replace_local(SET *s) {
    SET *patch=calloc(1,sizeof(*patch));unsigned i,j;BOOL ok=FALSE,same;
    char path[MAX_PATH],target[MAX_PATH],sub[32];
    if(!patch)return FALSE;
    /* Identity replacements need no CAB rewrite. Extract has already checked
     * every original member using FDI, before any new cabinet is emitted. */
    for(i=0;i<s->member_count;i++) {
        MEMBER *m=&s->members[i];
        if(m->replacement) {
            if(!join(path,s->files,m->name) || !same_file(path,m->replacement,&same))goto done;
            if(same)m->replacement=NULL;
        }
        m->placed=TRUE;m->placed_index=m->cabinet;m->packed_size=m->size;
        if(m->replacement && !local_boundary(&s->cabinets[m->cabinet])) {
            for(j=m->cabinet+1;j<s->cabinet_count;j++)if(local_boundary(&s->cabinets[j]))break;
            if(j==s->cabinet_count)goto done;
            m->placed_index=j;
        }
    }
    for(i=0;i<s->cabinet_count;i++) {
        BOOL removed=FALSE;
        memset(patch,0,sizeof(*patch));
        for(j=0;j<s->member_count;j++)if(s->members[j].replacement) {
            if(s->members[j].cabinet==i)removed=TRUE;
            if(s->members[j].placed_index==i)patch->members[patch->member_count++]=s->members[j];
        }
        if(!removed && !patch->member_count) {
            if(s->changed_only)continue;
            if(!join(path,s->input,s->cabinets[i].name) || !join(target,s->output,s->cabinets[i].name) || !CopyFileA(path,target,TRUE))goto done;
            continue;
        }
        if(patch->member_count) {
            patch->cabinet_count=1;strcpy_s(patch->cabinets[0].name,256,"local.cab");
            sprintf_s(sub,sizeof(sub),"local-%u",i);
            if(!join(patch->output,s->temp,sub) || !CreateDirectoryA(patch->output,NULL))goto done;
            strcpy_s(patch->temp,MAX_PATH,patch->output);
            for(j=0;j<patch->member_count;j++)patch->members[j].placed=FALSE;
            if(!pack(patch))goto done;
        }
        if(!local_cabinet(s,i,patch))goto done;
        for(j=0;j<patch->member_count;j++)member(s,patch->members[j].name)->packed_size=patch->members[j].packed_size;
    }
    ok=TRUE;
done:
    free(patch);return ok;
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
    s->creating=TRUE;s->cabinet_count=PACK_CABS;
    for(i=0;i<PACK_CABS;i++) {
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
static BOOL scan_directory(SET *s,const char *root) {
    WIN32_FIND_DATAA data;HANDLE find;char pattern[MAX_PATH];BOOL ok=TRUE;
    DWORD length=GetFullPathNameA(root,MAX_PATH,s->input,NULL);
    if(!length || length>=MAX_PATH || !join(pattern,s->input,"*.cab"))return FALSE;
    find=FindFirstFileA(pattern,&data);if(find==INVALID_HANDLE_VALUE)return FALSE;
    do {
        const char *extension=strrchr(data.cFileName,'.');
        if((data.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) ||
            !extension || !lib_base_text_ascii_equal(extension,".cab"))continue;
        if(!inventory(s,data.cFileName,stdout)){
            fprintf(stderr,"Cannot scan %s\n",data.cFileName);ok=FALSE;break;
        }
    }while(FindNextFileA(find,&data));
    if(ok && GetLastError()!=ERROR_NO_MORE_FILES)ok=FALSE;
    FindClose(find);return ok && fflush(stdout)==0;
}
static void usage(void) {
    fputs("Usage:\n"
          "  cab scan FLAT-DIRECTORY\n"
          "  cab list FIRST.CAB\n"
          "  cab extract FIRST.CAB NEW-DIRECTORY [MEMBER ...]\n"
          "  cab repack FIRST.CAB NEW-DIRECTORY [--replace MEMBER FILE]...\n"
          "  cab replace FIRST.CAB NEW-DIRECTORY [--changed-only] --replace MEMBER FILE [...]\n"
          "  cab pack FLAT-DIRECTORY NEW-DIRECTORY [--prefix NAME] [--cab-size BYTES]\n"
          "Output: files/ for extraction; CAB files and members.tsv for packing.\n"
          "Repack retains the original chain names/capacities (last CAB may grow).\n"
          "Pack uses NAME01.cab onward (default data, 1474560 bytes, at most 64 CABs).\n",stderr);
}
int main(int argc,char **argv) {
    SET *s;char first[MAX_PATH],*slash;FILE *manifest=NULL;int i,result=1;
    BOOL ok=FALSE,listing,extracting,repacking,creating,local;DWORD length;
    const char *prefix="data";unsigned capacity=1474560;
    if(argc<3){usage();return 64;}
    if(!strcmp(argv[1],"scan")) {
        if(argc!=3){usage();return 64;}
        s=calloc(1,sizeof(*s));if(!s)return 1;
        ok=scan_directory(s,argv[2]);free(s);return ok?0:1;
    }
    listing=!strcmp(argv[1],"list");extracting=!strcmp(argv[1],"extract");
    repacking=!strcmp(argv[1],"repack");creating=!strcmp(argv[1],"pack");
    local=!strcmp(argv[1],"replace");
    if((listing&&argc!=3)||(extracting&&argc<4)||
       ((repacking||creating)&&argc<4)||(local&&argc<7)||(!listing&&!extracting&&!repacking&&!creating&&!local)){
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
        if(!inventory(s,slash+1,NULL))goto done;
        if(listing){ok=report(s,stdout,FALSE);goto done;}
        for(i=0;i<(int)s->member_count;i++)s->members[i].save=repacking || (extracting && argc==4);
        if(extracting)for(i=4;i<argc;i++) {
            MEMBER *m=member(s,argv[i]);
            if(!m || m->save){result=2;goto done;}
            m->save=TRUE;
        }
        s->changed_only=local && !strcmp(argv[4],"--changed-only");
        if(repacking||local)for(i=s->changed_only?5:4;i<argc;i+=3) {
            MEMBER *m;
            if(i+2>=argc||strcmp(argv[i],"--replace")){result=64;goto done;}
            m=member(s,argv[i+1]);
            if(!m||m->replacement||strlen(argv[i+2])>=MAX_PATH){result=2;goto done;}
            m->save=TRUE;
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
    if(!(local?replace_local(s):pack(s)))goto done;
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
