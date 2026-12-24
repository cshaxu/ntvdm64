#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include "kvm/window/render.h"

#define SAMPLES 240u
#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL line %u error %lu\n",__LINE__,GetLastError());return 1;} } while(0)

static int compare_u64(const void *left,const void *right)
{
    const unsigned __int64 a=*(const unsigned __int64 *)left;
    const unsigned __int64 b=*(const unsigned __int64 *)right;
    return a<b ? -1 : a>b;
}

int main(void)
{
    const lib_u32 width=640u,height=480u;
    kvm_types_window_frame_storage *frame=calloc(1,sizeof(*frame));
    lib_u32 *surface=calloc((size_t)width*height,sizeof(*surface));
    unsigned __int64 samples[SAMPLES],total=0;
    LARGE_INTEGER frequency,start,end;
    lib_bool valid=LIB_FALSE;
    lib_window_rect changed;
    unsigned i;
    CHECK(frame && surface && QueryPerformanceFrequency(&frequency));
    CHECK(kvm_base_window_frame_prepare_graphics(frame,width,height,width)==LIB_STATUS_OK);
    CHECK(kvm_window_render_frame(&frame->frame,surface,width,height,&valid,&changed,NULL));
    for(i=0;i<SAMPLES;++i) {
        /* One changing pixel models a software-pointer move.  Rendering still
         * traverses the complete graphics surface to establish its damage. */
        frame->data.graphics->pixels[(i*7919u)%((size_t)width*height)]^=0x00ffffffu;
        CHECK(QueryPerformanceCounter(&start));
        CHECK(kvm_window_render_frame(&frame->frame,surface,width,height,&valid,&changed,NULL));
        CHECK(QueryPerformanceCounter(&end));
        samples[i]=(unsigned __int64)(end.QuadPart-start.QuadPart)*1000000u/frequency.QuadPart;
        total+=samples[i];
    }
    qsort(samples,SAMPLES,sizeof(samples[0]),compare_u64);
    printf("window-render graphics=%ux%u samples=%u per-frame-us p50=%llu p95=%llu max=%llu mean=%llu\n",
        width,height,SAMPLES,samples[SAMPLES/2],samples[(SAMPLES*95u)/100u],samples[SAMPLES-1],total/SAMPLES);
    free(surface);kvm_base_window_frame_release(frame);free(frame);return 0;
}
