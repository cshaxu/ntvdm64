#pragma once
#include "compat/runtime/storage_interface.h"

/* Keep the latency probe instrumented BitBlt and GdiFlush in this translation unit. */
static BOOL capture(HWND w, const char *prefix, const char *phase)
{
    RECT r; HDC src, dc; HBITMAP bitmap; HGDIOBJ old;
    BITMAPINFO info={0}; BITMAPFILEHEADER header={0}; void *pixels=NULL;
    DWORD bytes; char path[MAX_PATH]; BOOL ok=FALSE;
    char *name=NULL; lib_storage_file_writer *out=NULL;
    if (!GetClientRect(w,&r) || r.right<=0 || r.bottom<=0 || r.right>2048 || r.bottom>2048) return FALSE;
    bytes=(DWORD)(r.right*r.bottom*4); info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=r.right; info.bmiHeader.biHeight=-r.bottom;
    info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32;
    src=GetDC(w); if(!src)return FALSE; dc=CreateCompatibleDC(src);
    bitmap=CreateDIBSection(src,&info,DIB_RGB_COLORS,&pixels,NULL,0);
    if(!dc || !bitmap)goto done;
    old=SelectObject(dc,bitmap); ok=BitBlt(dc,0,0,r.right,r.bottom,src,0,0,SRCCOPY);
    GdiFlush(); SelectObject(dc,old); if(!ok)goto done;
    if(sprintf_s(path,sizeof(path),"%s-%s.bmp",prefix,phase)<0 || !(name=compat_runtime_storage_name_a(path)) ||
       lib_storage_file_writer_open(name,LIB_STORAGE_FILE_WRITER_TRUNCATE,&out)){ok=FALSE;goto done;}
    header.bfType=0x4d42;header.bfOffBits=sizeof(header)+sizeof(info.bmiHeader);header.bfSize=header.bfOffBits+bytes;
    ok=!lib_storage_file_writer_write(out,&header,sizeof(header)) &&
       !lib_storage_file_writer_write(out,&info.bmiHeader,sizeof(info.bmiHeader)) &&
       !lib_storage_file_writer_write(out,pixels,bytes);
    if(lib_storage_file_writer_close(&out))ok=FALSE;
done:
    lib_release(name);
    if(bitmap)DeleteObject(bitmap);if(dc)DeleteDC(dc);ReleaseDC(w,src);
    printf("capture=%s ok=%d\n",phase,ok); return ok;
}
