#pragma once

/* Keep instrumented BitBlt and GdiFlush in the latency probe translation unit. */
static BOOL read_region(HWND w, int left, int top, int width, int height, BOOL *pattern, DWORD *result)
{
    HDC src = GetDC(w), dc;
    HBITMAP bitmap; HGDIOBJ old; DWORD *pixels = NULL;
    BITMAPINFO info = {0}; DWORD hash = 2166136261u; int i;
    if (pattern) *pattern = FALSE;
    if (!src) return 0;
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width; info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32;
    dc = CreateCompatibleDC(src);
    bitmap = CreateDIBSection(src, &info, DIB_RGB_COLORS, (void **)&pixels, NULL, 0);
    if (!dc || !bitmap) { if (bitmap) DeleteObject(bitmap); if (dc) DeleteDC(dc); ReleaseDC(w,src); return 0; }
    old = SelectObject(dc, bitmap);
    BOOL copied=BitBlt(dc, 0, 0, width, height, src, left, top, SRCCOPY);
    if (!copied) hash = 0;
    else { GdiFlush(); for (i=0; i<width*height; ++i) {
        hash = (hash ^ (pixels[i]&0xffffffu))*16777619u;
        if (pattern && (pixels[i]&0xffffffu)!=(pixels[0]&0xffffffu)) *pattern=TRUE;
    } }
    SelectObject(dc, old); DeleteObject(bitmap); DeleteDC(dc); ReleaseDC(w, src);
    *result=hash;
    return copied;
}
static DWORD region_hash_detail(HWND w, int left, int top, int width, int height, BOOL *pattern)
{
    DWORD hash=0;
    read_region(w,left,top,width,height,pattern,&hash);
    return hash;
}
static DWORD region_hash(HWND w, int left, int top, int width, int height)
{
    return region_hash_detail(w,left,top,width,height,NULL);
}
static BOOL capture(HWND w, const char *prefix, const char *phase)
{
    RECT r;
    (void)prefix;
    if (!GetClientRect(w,&r) || r.right<=0 || r.bottom<=0 || r.right>2048 || r.bottom>2048) return FALSE;
    DWORD hash=0;
    BOOL ok=read_region(w,0,0,r.right,r.bottom,NULL,&hash);
    printf("capture=%s ok=%d hash=%08lx\n",phase,ok,hash);
    return ok;
}
