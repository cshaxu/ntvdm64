/* Original CGA/EGA/LUT/munge sources, controlled memory DIB and only
 * the native invalidation sink replaced. No windows or guest are created. */
#include <windows.h>
#include <insignia.h>
#include <host_def.h>
#include <xt.h>
#include <gvi.h>
#include <gmi.h>
#include <gfx_upd.h>
#include <egagraph.h>
#include <egacpu.h>
#include <egaports.h>
#include <conapi.h>
#include <nt_graph.h>
#include <nt_cga.h>
#include <nt_ega.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#undef CloseHandle
SCREEN_DESCRIPTION sc;
DISPLAY_GLOBS PCDisplay;
struct EGA_GLOBALS EGA_GRAPH;
int host_screen_scale=2;
/* Text storage is supplied below. Unused graph services must not be reached.
 * They are outside this fixture. Fail immediately if a tested path enters one;
 * these boundaries must never stand in for a successful original operation. */
PBYTE textBuffer;
int now_height,now_width;
VOID closeGraphicsBuffer(void){fputs("UNEXPECTED text teardown\n",stderr);exit(90);}
void high_stretch3(unsigned char *buffer,int length)
{(void)buffer;(void)length;fputs("UNEXPECTED mono stretch3\n",stderr);exit(91);}
void high_stretch4(unsigned char *buffer,int length)
{(void)buffer;(void)length;fputs("UNEXPECTED mono stretch4\n",stderr);exit(92);}
enum{MVDM_HOST_HOST_TEST_PITCH=256,MVDM_HOST_HOST_TEST_ROWS=64,MVDM_HOST_HOST_TEST_GUARD=64,MVDM_HOST_HOST_TEST_BYTES=MVDM_HOST_HOST_TEST_PITCH*MVDM_HOST_HOST_TEST_ROWS+2*MVDM_HOST_HOST_TEST_GUARD};
static unsigned char mvdm_host_host_test_source[1024],mvdm_host_host_test_saved_source[1024],mvdm_host_host_test_frame[MVDM_HOST_HOST_TEST_BYTES],mvdm_host_host_test_expected[MVDM_HOST_HOST_TEST_BYTES];
static unsigned mvdm_host_host_test_checks,mvdm_host_host_test_failures,mvdm_host_host_test_callbacks,mvdm_host_host_test_cases;
static SMALL_RECT mvdm_host_host_test_observed;
#define MVDM_HOST_HOST_TEST_CHECK(x) do{++mvdm_host_host_test_checks;if(!(x)){if(mvdm_host_host_test_failures<8)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);++mvdm_host_host_test_failures;}}while(0)
BOOL WINAPI InvalidateConsoleDIBits(HANDLE output,PSMALL_RECT rect)
{
    MVDM_HOST_HOST_TEST_CHECK(output==(HANDLE)1);++mvdm_host_host_test_callbacks;mvdm_host_host_test_observed=*rect;
    MVDM_HOST_HOST_TEST_CHECK(memcmp(mvdm_host_host_test_frame,mvdm_host_host_test_expected,sizeof(mvdm_host_host_test_frame))==0); /* complete pixels before publish */
    return TRUE;
}
typedef void (*mvdm_host_host_test_painter)(int,int,int,int,int);
static mvdm_host_host_test_painter mvdm_host_host_test_ega_med[]={nt_ega_med_graph_std,nt_ega_med_graph_big,nt_ega_med_graph_huge};
static mvdm_host_host_test_painter mvdm_host_host_test_ega_hi[]={nt_ega_hi_graph_std,nt_ega_hi_graph_big,nt_ega_hi_graph_huge};
static mvdm_host_host_test_painter mvdm_host_host_test_cga_med[]={nt_cga_colour_med_graph_std,nt_cga_colour_med_graph_big,nt_cga_colour_med_graph_huge};
static void mvdm_host_host_test_clear_case(void)
{memset(mvdm_host_host_test_frame,0xa5,sizeof(mvdm_host_host_test_frame));memcpy(mvdm_host_host_test_expected,mvdm_host_host_test_frame,sizeof(mvdm_host_host_test_frame));memcpy(mvdm_host_host_test_saved_source,mvdm_host_host_test_source,sizeof(mvdm_host_host_test_source));}
static void mvdm_host_host_test_finish_case(unsigned before,int left,int top,int width,int height)
{
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_callbacks==before+1);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_observed.Left==left && mvdm_host_host_test_observed.Top==top && mvdm_host_host_test_observed.Right==left+width-1 && mvdm_host_host_test_observed.Bottom==top+height-1);
    MVDM_HOST_HOST_TEST_CHECK(memcmp(mvdm_host_host_test_frame,mvdm_host_host_test_expected,sizeof(mvdm_host_host_test_frame))==0);MVDM_HOST_HOST_TEST_CHECK(memcmp(mvdm_host_host_test_source,mvdm_host_host_test_saved_source,sizeof(mvdm_host_host_test_source))==0);
    SetLastError(0);MVDM_HOST_HOST_TEST_CHECK(!ReleaseMutex(sc.ConsoleBufInfo.hMutex) && GetLastError()==ERROR_NOT_OWNER);
    ++mvdm_host_host_test_cases;
}
static void mvdm_host_host_test_ega_case(unsigned sample,unsigned mask,unsigned scale,int medium)
{
    int width=1+(int)(sample%3),height=1+(int)(sample%2),offset=1+(int)(sample%4);
    int x=8,y=(int)(sample%4),pixels=(int)(8+4*scale),left=x*(int)(2+scale)/2;
    int top=medium?y*(int)(2+scale):(scale==1?(3*y+1)/2:y*(int)(2+scale)/2);
    int row,g,p,ox,repeat,dy=top;unsigned before=mvdm_host_host_test_callbacks;
    host_screen_scale=2+(int)scale;PCDisplay.offset_per_line=11;EGA_GRAPH.plane_mask=(int)mask;
    memset(mvdm_host_host_test_source,0x6d,sizeof(mvdm_host_host_test_source));
    for(row=0;row<height;++row)for(g=0;g<width;++g)for(p=0;p<4;++p)
        mvdm_host_host_test_source[4*(offset+row*PCDisplay.offset_per_line+g)+p]=(BYTE)(sample+(unsigned)(73*p+19*row+31*g));
    mvdm_host_host_test_clear_case();
    for(row=0;row<height;++row){
        repeat=medium?(int)(2+scale):(scale==1?((3*(y+row+1)+1)/2-(3*(y+row)+1)/2):1+(int)scale/2);
        for(ox=0;ox<width*pixels;++ox){
            int src_pixel=((2*ox+1)*8)/(2*pixels),group=src_pixel/8,bit=7-src_pixel%8;
            unsigned value=0;int r;
            for(p=0;p<4;++p)if(mask&(1u<<p))value|=((mvdm_host_host_test_source[4*(offset+row*PCDisplay.offset_per_line+group)+p]>>bit)&1u)<<p;
            for(r=0;r<repeat;++r)mvdm_host_host_test_expected[MVDM_HOST_HOST_TEST_GUARD+(dy+r)*MVDM_HOST_HOST_TEST_PITCH+left+ox]=(BYTE)value;
        }
        dy+=repeat;
    }
    (medium?mvdm_host_host_test_ega_med[scale]:mvdm_host_host_test_ega_hi[scale])(offset,x,y,width,height);
    mvdm_host_host_test_finish_case(before,left,top,width*pixels,dy-top);
}
static void mvdm_host_host_test_cga_case(unsigned sample,unsigned scale,unsigned parity)
{
    int offset=4+(int)parity,x=8,y=2,len=1+(int)(sample%3),pixels=(int)(8+4*scale);
    int left=x*(int)(2+scale)/2,top=y*(int)(2+scale)/2,ox,r;unsigned before=mvdm_host_host_test_callbacks;
    host_screen_scale=2+(int)scale;
    for(ox=0;ox<(int)sizeof(mvdm_host_host_test_source);++ox)mvdm_host_host_test_source[ox]=(BYTE)(sample+(unsigned)(ox*37));
    mvdm_host_host_test_clear_case();
    for(ox=0;ox<len*pixels;++ox){
        int src_pixel=((2*ox+1)*4)/(2*pixels),group=src_pixel/4,bit=6-2*(src_pixel%4);
        /* Standard CGA consumes CHAIN2 lanes: byte pairs are eight bytes
         * apart in the planar store. Scaled painters retain their packed view. */
        int address=scale==0
            ? ((offset/4)*8+offset%4)+8*(group/2)+(group%2?(parity?7:1):0)
            : offset+4*(group/2)+(group%2?(parity?3:1):0);
        BYTE value=(mvdm_host_host_test_source[address]>>bit)&3;
        for(r=0;r<(int)(2+scale);++r)mvdm_host_host_test_expected[MVDM_HOST_HOST_TEST_GUARD+(top+r)*MVDM_HOST_HOST_TEST_PITCH+left+ox]=value;
    }
    mvdm_host_host_test_cga_med[scale](offset,x,y,len,1);
    mvdm_host_host_test_finish_case(before,left,top,len*pixels,(int)(2+scale));
}
/* CHAIN2 source cells occupy eight bytes. The registered destination
 * always has 80 four-byte cells per row, even in 40-column mode. */
static void mvdm_host_host_test_text_case(int columns, int x, int y, int width, int height)
{
    static BYTE planes[80*50*8], cells[80*50*4], want[80*50*4];
    int row, col, first=y*columns+x;
    int shown=width>columns-x?columns-x:width;
    int lines=height>50-y?50-y:height;
    unsigned before=mvdm_host_host_test_callbacks;
    memset(planes,0x5c,sizeof planes);
    memset(cells,0xa5,sizeof cells);
    memset(want,0xa5,sizeof want);
    PCDisplay.screen_ptr=planes;
    PCDisplay.offset_per_line=columns*2;
    PCDisplay.chars_per_line=columns;
    PCDisplay.pix_char_width=columns==40?16:8;
    PCDisplay.char_height=8;
    PCDisplay.pc_pix_height=PCDisplay.host_pix_height=1;
    sc.OutputHandle=(HANDLE)1;
    now_width=columns;
    now_height=50;
    textBuffer=cells;
    for(row=0;row<lines;row++)for(col=0;col<shown;col++){
        BYTE *cell=planes+(first+row*columns+col)*8;
        cell[0]=(BYTE)(0x30+row);
        cell[1]=(BYTE)(0x10+col);
        memcpy(want+((y+row)*80+x+col)*4,cell,4);
    }
    nt_text(first*4,x*PCDisplay.pix_char_width,y*8,width*2,height);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_callbacks==before+1);
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_observed.Left==x && mvdm_host_host_test_observed.Top==y &&
        mvdm_host_host_test_observed.Right==x+shown-1 && mvdm_host_host_test_observed.Bottom==y+lines-1);
    MVDM_HOST_HOST_TEST_CHECK(!memcmp(want,cells,sizeof cells));
}

int main(void)
{
    BITMAPINFO info;unsigned sample,mask,scale,parity,before;int medium;
    memset(&info,0,sizeof(info));info.bmiHeader.biWidth=MVDM_HOST_HOST_TEST_PITCH;info.bmiHeader.biHeight=-MVDM_HOST_HOST_TEST_ROWS;info.bmiHeader.biBitCount=8;
    sc.ScreenBufHandle=(HANDLE)1;sc.ConsoleBufInfo.lpBitMapInfo=&info;sc.ConsoleBufInfo.lpBitMap=mvdm_host_host_test_frame+MVDM_HOST_HOST_TEST_GUARD;
    sc.ConsoleBufInfo.hMutex=CreateMutex(NULL,FALSE,NULL);if(!sc.ConsoleBufInfo.hMutex)return 2;
    EGA_GRAPH.regen_ptr[0]=mvdm_host_host_test_source;PCDisplay.screen_ptr=mvdm_host_host_test_source;
    nt_init_ega_med_graph();nt_init_ega_hi_graph();nt_init_cga_colour_med_graph();
    MVDM_HOST_HOST_TEST_CHECK(sc.BitsPerPixel==8);
    for(sample=0;sample<256;++sample)for(mask=0;mask<16;++mask)
        for(scale=0;scale<3;++scale)for(medium=0;medium<2;++medium)mvdm_host_host_test_ega_case(sample,mask,scale,medium);
    for(sample=0;sample<256;++sample)for(scale=0;scale<3;++scale)for(parity=0;parity<2;++parity)mvdm_host_host_test_cga_case(sample,scale,parity);
    /* Reinitialization must leave the same conversion data. */
    nt_init_ega_med_graph();nt_init_ega_hi_graph();nt_init_cga_colour_med_graph();mvdm_host_host_test_ega_case(91,7,1,1);mvdm_host_host_test_cga_case(91,1,1);
    before=mvdm_host_host_test_callbacks;sc.ScreenBufHandle=NULL;
    for(scale=0;scale<3;++scale){mvdm_host_host_test_ega_med[scale](0,0,0,1,1);mvdm_host_host_test_ega_hi[scale](0,0,0,1,1);mvdm_host_host_test_cga_med[scale](0,0,0,1,1);}
    MVDM_HOST_HOST_TEST_CHECK(mvdm_host_host_test_callbacks==before);
    MVDM_HOST_HOST_TEST_CHECK(CloseHandle(sc.ConsoleBufInfo.hMutex));
    printf("PLANAR_OBJECT_CONTRACT checks=%u failures=%u callbacks=%u cases=%u\n",mvdm_host_host_test_checks,mvdm_host_host_test_failures,mvdm_host_host_test_callbacks,mvdm_host_host_test_cases);
    for(int columns=40;columns<=80;columns+=40){
        mvdm_host_host_test_text_case(columns,3,1,5,1);
        mvdm_host_host_test_text_case(columns,0,0,5,2);
        mvdm_host_host_test_text_case(columns,3,1,5,2);
        mvdm_host_host_test_text_case(columns,0,0,columns,25);
        mvdm_host_host_test_text_case(columns,columns-6,48,6,2);
        mvdm_host_host_test_text_case(columns,columns-1,3,3,1);
        mvdm_host_host_test_text_case(columns,5,49,2,3);
    }
    printf("TEXT_STRIDE cases=14 failures=%u\n",mvdm_host_host_test_failures);
    return mvdm_host_host_test_failures?1:0;
}
