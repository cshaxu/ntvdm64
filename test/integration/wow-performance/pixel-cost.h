/* Private single SOL UI-thread diagnostic. No file writes in the measured region.
 * A mapped trace lives until this isolated worker exits. */
typedef struct {
    LARGE_INTEGER stamp[7];
    DWORD write, dc, x, y, color, result, kind, window, bitmap, dib;
} pixel_row;
typedef struct {
    DWORD thread, count, overflow, hz;
    LARGE_INTEGER overhead;
    pixel_row row[65536];
} pixel_trace;
static pixel_trace *pixels;
static pixel_row current_pixel;
static BOOL pixel_busy;

static void pixel_stamp(int n)
{
    QueryPerformanceCounter(&current_pixel.stamp[n]);
}

static void pixel_init(void)
{
    char path[MAX_PATH];
    LARGE_INTEGER hz;
    HANDLE file, mapping;
    DWORD len = GetEnvironmentVariableA("WOW_PIXEL_FILE",path,sizeof(path));
    if (!len || len >= sizeof(path)) ExitProcess(101);
    file=CreateFileA(path,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_NEW,0,NULL);
    if (file==INVALID_HANDLE_VALUE) ExitProcess(102);
    mapping=CreateFileMappingA(file,NULL,PAGE_READWRITE,0,sizeof(*pixels),NULL);
    CloseHandle(file);
    if (!mapping) ExitProcess(103);
    pixels=MapViewOfFile(mapping,FILE_MAP_WRITE,0,0,0);
    CloseHandle(mapping);
    if (!pixels) ExitProcess(104);
    QueryPerformanceFrequency(&hz);
    pixels->thread=GetCurrentThreadId();
    pixels->hz=hz.LowPart;
    {
        LARGE_INTEGER a,b;
        int i;
        QueryPerformanceCounter(&a);
        for (i=0;i<10000;i++) QueryPerformanceCounter(&b);
        pixels->overhead.QuadPart=b.QuadPart-a.QuadPart;
    }
}

static BOOL pixel_begin(DWORD id)
{
    DWORD saved;
    if (id!=ITID_GetPixel && id!=ITID_SetPixel) return FALSE;
    saved=GetLastError();
    if (!pixels) pixel_init();
    if (pixels->thread!=GetCurrentThreadId() || pixel_busy || pixels->count>=ARRAYSIZE(pixels->row)) {
        pixels->overflow=1;
        return FALSE;
    }
    pixel_busy=TRUE;
    SetLastError(saved);
    pixel_stamp(0);
    return TRUE;
}

static COLORREF WINAPI pixel_get(HDC dc, int x, int y)
{
    COLORREF value;
    pixel_stamp(2);
    value=GetPixel(dc,x,y);
    pixel_stamp(3);
    return value;
}

static COLORREF WINAPI pixel_set(HDC dc, int x, int y, COLORREF color)
{
    COLORREF value;
    pixel_stamp(2);
    value=SetPixel(dc,x,y,color);
    pixel_stamp(3);
    return value;
}

static DWORD pixel_target(DWORD id)
{
    return id==ITID_GetPixel ? (DWORD)pixel_get : (DWORD)pixel_set;
}

static void pixel_end(DWORD id,const DWORD *args,DWORD result)
{
    DWORD saved;
    pixel_row *r=&current_pixel;
    pixel_stamp(4);
    saved=GetLastError();
    /* Classify on DC transitions outside the timers. No per-pixel GDI queries. */
    if (!pixels->count || r->dc!=args[0]) {
        HDC dc=(HDC)args[0];
        r->kind=GetObjectType(dc);
        r->window=r->kind==OBJ_DC ? (DWORD)WindowFromDC(dc) : 0;
        r->bitmap=r->dib=0;
        if (r->kind==OBJ_MEMDC) {
            DIBSECTION ds;
            r->bitmap=(DWORD)GetCurrentObject(dc,OBJ_BITMAP);
            r->dib=GetObjectW((HGDIOBJ)r->bitmap,sizeof(ds),&ds)==sizeof(ds) && ds.dsBm.bmBits;
        }
    }
    r->dc=args[0];
    r->x=args[1];
    r->y=args[2];
    r->write=id==ITID_SetPixel;
    r->color=r->write ? args[3] : 0;
    r->result=result;
    pixels->row[pixels->count++]=*r;
    pixel_busy=FALSE;
    SetLastError(saved);
}
