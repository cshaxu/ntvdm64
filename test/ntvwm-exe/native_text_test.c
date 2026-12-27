#include "ntvwm-exe/native_text.h"
#include <stdio.h>
#include <string.h>

static unsigned ntvwm_exe_test_checks,ntvwm_exe_test_failures;
#define NTVWM_EXE_TEST_CHECK(test) do {++ntvwm_exe_test_checks;if(!(test)){++ntvwm_exe_test_failures;fprintf(stderr,"FAIL line=%d %s\n",__LINE__,#test);}} while(0)
static void ntvwm_exe_test_pointer_overlay(void)
{
    struct { compat_console_text_style style; uint8_t cells[2]; } frame = {0};
    compat_console_video_description description = {0};
    ntvwm_exe_mouse mouse = {0};
    INPUT_RECORD input[2];
    compat_console_frame_mouse_input enter = {0};
    DWORD count = 0;
    frame.style.font_height = 16;
    frame.style.fonts[0][65][0] = 0x7e;
    frame.cells[0] = 'A'; frame.cells[1] = 7;
    description.kind = COMPAT_CONSOLE_VIDEO_TEXT_FRAME;
    description.width = description.height = 1; description.stride = 2;
    description.bytes = sizeof(compat_console_text_style) + 2;
    description.palette[7] = 0xaaaaaa;
    NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_geometry(&mouse, (SMALL_RECT){0, 0, 0, 0}, 16));
    enter.action = CONSOLE_MOUSE_ENTER; enter.width = 8; enter.height = 16;
    NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&mouse, &enter, input, &count));
    NTVWM_EXE_TEST_CHECK(mouse.visible);
    ntvwm_exe_mouse_compose(ntvwm_exe_pointer_cell(&mouse), &description, (BYTE *)&frame);
    NTVWM_EXE_TEST_CHECK(frame.cells[0] == 'A' && frame.cells[1] == (7 ^ 0x77));
    NTVWM_EXE_TEST_CHECK(frame.style.fonts[0][65][0] == 0x7e);
}

int main(void)
{
    CONSOLE_SCREEN_BUFFER_INFOEX screen={sizeof(screen)};
    CONSOLE_CURSOR_INFO cursor={20,TRUE};CHAR_INFO cells[12]={0};
    compat_console_text_style font={0},*style;compat_console_video_description description;
    BYTE *payload=NULL;
    unsigned i,height;DWORD error;
    ntvwm_exe_test_pointer_overlay();
    screen.dwSize=(COORD){6,2};screen.srWindow=(SMALL_RECT){1,0,4,1};
    screen.dwCursorPosition=(COORD){3,1};screen.ColorTable[1]=RGB(12,34,56);
    for(i=0;i<12;++i){cells[i].Char.UnicodeChar=L'A';cells[i].Attributes=0x17;}
    cells[1].Char.UnicodeChar=0x263a;
    cells[2].Char.UnicodeChar=0x2502;
    cells[3].Char.UnicodeChar=0x2302;
    cells[4].Char.UnicodeChar=L'Z';cells[4].Attributes=0x1e|COMMON_LVB_REVERSE_VIDEO;
    cells[7].Char.UnicodeChar=0xd83d;cells[8].Char.UnicodeChar=0xde00;
    cells[9].Char.UnicodeChar=0x4e00;cells[9].Attributes|=COMMON_LVB_LEADING_BYTE;
    cells[10].Char.UnicodeChar=0x4e00;cells[10].Attributes|=COMMON_LVB_TRAILING_BYTE;
    for(i=0;i<sizeof(font.fonts);++i)((BYTE *)font.fonts)[i]=(BYTE)(i*37+(i>>8));
    for(height=14;height<=32;height+=18) {
        font.font_height=height;font.attribute_font_select=height==32;
        error=ntvwm_exe_text_frame_pack(&screen,&cursor,cells,12,&font,&description,&payload);
        NTVWM_EXE_TEST_CHECK(error==0);if(error)break;
        style=(compat_console_text_style *)payload;
        NTVWM_EXE_TEST_CHECK(description.kind==COMPAT_CONSOLE_VIDEO_TEXT_FRAME && description.depth==0);
        NTVWM_EXE_TEST_CHECK(description.width==4 && description.height==2 && description.stride==8);
        NTVWM_EXE_TEST_CHECK(description.bytes==sizeof(font)+16);
        NTVWM_EXE_TEST_CHECK(description.palette[1]==0x0c2238 && description.palette[16]==0);
        NTVWM_EXE_TEST_CHECK(memcmp(style->fonts,font.fonts,sizeof(font.fonts))==0);
        NTVWM_EXE_TEST_CHECK(style->attribute_font_select==font.attribute_font_select);
        NTVWM_EXE_TEST_CHECK(style->cursor_column==2 && style->cursor_row==1 && style->cursor_visible==1);
        NTVWM_EXE_TEST_CHECK(style->cursor_start+style->cursor_height==(int)height);
        NTVWM_EXE_TEST_CHECK(style->cursor_height1==0);
        NTVWM_EXE_TEST_CHECK(payload[sizeof(font)]==1 && payload[sizeof(font)+2]==0xb3);
        NTVWM_EXE_TEST_CHECK(payload[sizeof(font)+4]==127 && payload[sizeof(font)+6]=='Z');
        NTVWM_EXE_TEST_CHECK(payload[sizeof(font)+7]==0xe1);
        NTVWM_EXE_TEST_CHECK(payload[sizeof(font)+8]=='?' && payload[sizeof(font)+10]==' ');
        NTVWM_EXE_TEST_CHECK(payload[sizeof(font)+12]=='?' && payload[sizeof(font)+14]==' ');
        HeapFree(GetProcessHeap(),0,payload);payload=NULL;
    }
    /* A horizontally scrolled viewport can begin at the second UTF-16 cell.
     * Its predecessor remains in the captured buffer, outside the viewport. */
    cells[0].Char.UnicodeChar=0xd83d;cells[1].Char.UnicodeChar=0xde00;
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_text_frame_pack(&screen,&cursor,cells,12,&font,&description,&payload)==0);
    if(payload) {
        NTVWM_EXE_TEST_CHECK(payload[sizeof(font)]==' ');
        HeapFree(GetProcessHeap(),0,payload);payload=NULL;
    }
    cells[0].Char.UnicodeChar=L'A';cells[1].Char.UnicodeChar=0xde00;
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_text_frame_pack(&screen,&cursor,cells,12,&font,&description,&payload)==0);
    if(payload) {
        NTVWM_EXE_TEST_CHECK(payload[sizeof(font)]=='?');
        HeapFree(GetProcessHeap(),0,payload);payload=NULL;
    }
    cells[1].Attributes|=COMMON_LVB_UNDERSCORE;
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_text_frame_pack(&screen,&cursor,cells,12,&font,&description,&payload)==0);
    if(payload) {
        NTVWM_EXE_TEST_CHECK(description.stride==12 && description.bytes==sizeof(font)+24);
        NTVWM_EXE_TEST_CHECK(payload[sizeof(font)+2]==COMPAT_CONSOLE_TEXT_UNDERLINE);
        HeapFree(GetProcessHeap(),0,payload);payload=NULL;
    }
    cells[1].Attributes=0x17;
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_text_frame_pack(&screen,&cursor,cells,11,&font,&description,&payload)==ERROR_INVALID_DATA);
    screen.srWindow.Left=-1;
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_text_frame_pack(&screen,&cursor,cells,12,&font,&description,&payload)==ERROR_INVALID_DATA);
    screen.srWindow.Left=1;font.font_height=33;
    NTVWM_EXE_TEST_CHECK(ntvwm_exe_text_frame_pack(&screen,&cursor,cells,12,&font,&description,&payload)==ERROR_INVALID_DATA);
    {
        CHAR_INFO *page=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,4000*sizeof(*page));
        NTVWM_EXE_TEST_CHECK(page!=NULL);
        if(page) {
            for(i=0;i<4000;++i){page[i].Char.UnicodeChar=L'A';page[i].Attributes=7;}
            screen.dwSize=(COORD){80,50};screen.srWindow=(SMALL_RECT){0,0,79,49};
            screen.dwCursorPosition=(COORD){79,49};font.font_height=16;
            NTVWM_EXE_TEST_CHECK(!ntvwm_exe_text_frame_pack(&screen,&cursor,page,4000,&font,&description,&payload));
            if(payload) {
                ntvwm_exe_mouse mouse={0},saved;
                compat_console_frame_mouse_input motion={0};INPUT_RECORD events[2];DWORD event_count=0;
                BYTE *text=payload+sizeof(compat_console_text_style);
                NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_geometry(&mouse,screen.srWindow,16));
                ntvwm_exe_mouse_compose(ntvwm_exe_pointer_cell(&mouse),&description,payload);
                NTVWM_EXE_TEST_CHECK(text[(25*80+40)*2+1]==7);
                motion.action=CONSOLE_MOUSE_ENTER;
                motion.width=640;motion.height=800;
                NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&mouse,&motion,events,&event_count) && !event_count);
                ntvwm_exe_mouse_compose(ntvwm_exe_pointer_cell(&mouse),&description,payload);
                NTVWM_EXE_TEST_CHECK(text[(25*80+40)*2+1]==(7^0x77));
                NTVWM_EXE_TEST_CHECK(page[25*80+40].Attributes==7);
                NTVWM_EXE_TEST_CHECK(((compat_console_text_style *)payload)->cursor_column==79);
                NTVWM_EXE_TEST_CHECK(((compat_console_text_style *)payload)->cursor_row==49);
                HeapFree(GetProcessHeap(),0,payload);payload=NULL;
                NTVWM_EXE_TEST_CHECK(!ntvwm_exe_text_frame_pack(&screen,&cursor,page,4000,&font,&description,&payload));
                motion.action=COMPAT_CONSOLE_MOUSE_MOVE;motion.dx=INT_MAX;motion.dy=INT_MAX;
                motion.control=SHIFT_PRESSED;motion.buttons=1;
                NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&mouse,&motion,events,&event_count) && event_count==2);
                NTVWM_EXE_TEST_CHECK(events[0].Event.MouseEvent.dwMousePosition.X==79 &&
                    events[0].Event.MouseEvent.dwMousePosition.Y==49);
                NTVWM_EXE_TEST_CHECK(events[0].Event.MouseEvent.dwEventFlags==MOUSE_MOVED &&
                    !events[0].Event.MouseEvent.dwButtonState);
                NTVWM_EXE_TEST_CHECK(events[1].Event.MouseEvent.dwButtonState==FROM_LEFT_1ST_BUTTON_PRESSED &&
                    events[1].Event.MouseEvent.dwControlKeyState==SHIFT_PRESSED);
                ntvwm_exe_mouse_compose(ntvwm_exe_pointer_cell(&mouse),&description,payload);
                text=payload+sizeof(compat_console_text_style);
                NTVWM_EXE_TEST_CHECK(text[(25*80+40)*2+1]==7 && text[3999*2+1]==(7^0x77));
                NTVWM_EXE_TEST_CHECK(page[3999].Attributes==7 && description.kind==COMPAT_CONSOLE_VIDEO_TEXT_FRAME);
                saved=mouse;motion.buttons=32;
                NTVWM_EXE_TEST_CHECK(ntvwm_exe_mouse_input(&mouse,&motion,events,&event_count)==ERROR_INVALID_DATA);
                NTVWM_EXE_TEST_CHECK(!memcmp(&mouse,&saved,sizeof(mouse)));
                motion=(compat_console_frame_mouse_input){0};motion.action=CONSOLE_MOUSE_LEAVE;
                NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&mouse,&motion,events,&event_count) && event_count==1);
                NTVWM_EXE_TEST_CHECK(!events[0].Event.MouseEvent.dwButtonState && !mouse.visible);
                NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&mouse,&motion,events,&event_count) && !event_count);
                NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_geometry(&mouse,(SMALL_RECT){20,100,59,124},8));
                NTVWM_EXE_TEST_CHECK(mouse.x==319 && mouse.y==199);
                motion.width=320;motion.height=200;
                motion.action=COMPAT_CONSOLE_MOUSE_MOVE;motion.dx=-1;motion.dy=-1;
                NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&mouse,&motion,events,&event_count) && event_count==1);
                NTVWM_EXE_TEST_CHECK(events[0].Event.MouseEvent.dwMousePosition.X==59 &&
                    events[0].Event.MouseEvent.dwMousePosition.Y==124);
                NTVWM_EXE_TEST_CHECK(description.width==80 && description.height==50 && description.stride==160);
                HeapFree(GetProcessHeap(),0,payload);payload=NULL;
            }
            HeapFree(GetProcessHeap(),0,page);
        }
    }
    {
        static const unsigned rows[]={22,25,28,43,50};
        ntvwm_exe_mouse mouse={0},other={0},saved;
        INPUT_RECORD events[2];DWORD count;
        compat_console_frame_mouse_input motion={0};
        for(i=0;i<ARRAYSIZE(rows);++i) {
            unsigned font_height=rows[i]>=43 ? 8 : rows[i]==28 ? 14 : 16;
            NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_geometry(&mouse,(SMALL_RECT){0,100,79,(SHORT)(99+rows[i])},font_height));
            motion=(compat_console_frame_mouse_input){INT_MAX,INT_MAX,640,(uint16_t)(rows[i]*font_height),
                LEFT_ALT_PRESSED,0,COMPAT_CONSOLE_MOUSE_MOVE};
            NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&mouse,&motion,events,&count));
            NTVWM_EXE_TEST_CHECK(mouse.x==639 && mouse.y==(LONG)(rows[i]*font_height-1) && !mouse.buttons);
            NTVWM_EXE_TEST_CHECK(count==1 && events[0].Event.MouseEvent.dwMousePosition.X==79 &&
                events[0].Event.MouseEvent.dwMousePosition.Y==(SHORT)(99+rows[i]));
            NTVWM_EXE_TEST_CHECK(events[0].Event.MouseEvent.dwControlKeyState==LEFT_ALT_PRESSED);
            motion.dx=INT_MIN;motion.dy=INT_MIN;
            NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&mouse,&motion,events,&count) && count==1);
            NTVWM_EXE_TEST_CHECK(!mouse.x && !mouse.y && events[0].Event.MouseEvent.dwMousePosition.Y==100);
        }
        NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_geometry(&other,(SMALL_RECT){0,0,79,24},16));
        motion=(compat_console_frame_mouse_input){INT_MIN,INT_MIN,640,400,0,0,COMPAT_CONSOLE_MOUSE_MOVE};
        NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&other,&motion,events,&count) &&
            !other.x && !other.y && count==1);
        motion.dx=639;motion.dy=399;motion.buttons=1;
        NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&other,&motion,events,&count) &&
            other.x==639 && other.y==399 && count==2 &&
            events[1].Event.MouseEvent.dwMousePosition.X==79 &&
            events[1].Event.MouseEvent.dwMousePosition.Y==24);
        motion.buttons=0;motion.dx=-639;motion.dy=-399;
        NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&other,&motion,events,&count) &&
            !other.x && !other.y && count==2);
        saved=other;motion=(compat_console_frame_mouse_input){0,0,640,400,0,3,COMPAT_CONSOLE_MOUSE_MOVE};
        NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&mouse,&motion,events,&count) && count==1);
        NTVWM_EXE_TEST_CHECK(events[0].Event.MouseEvent.dwButtonState==
            (FROM_LEFT_1ST_BUTTON_PRESSED|RIGHTMOST_BUTTON_PRESSED));
        NTVWM_EXE_TEST_CHECK(!memcmp(&other,&saved,sizeof(other)));
        motion.buttons=31;motion.action=COMPAT_CONSOLE_MOUSE_DOUBLE;
        NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&mouse,&motion,events,&count) && count==1 &&
            events[0].Event.MouseEvent.dwButtonState==31 && events[0].Event.MouseEvent.dwEventFlags==DOUBLE_CLICK);
        motion.action=COMPAT_CONSOLE_MOUSE_WHEEL;motion.dy=-60;saved=mouse;
        NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&mouse,&motion,events,&count) && count==1 &&
            events[0].Event.MouseEvent.dwButtonState==MAKELONG(31,-60) &&
            events[0].Event.MouseEvent.dwEventFlags==MOUSE_WHEELED && !memcmp(&mouse,&saved,sizeof(mouse)));
        motion.dx=120;
        NTVWM_EXE_TEST_CHECK(ntvwm_exe_mouse_input(&mouse,&motion,events,&count)==ERROR_INVALID_DATA && !count);
        motion.dy=0;
        NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&mouse,&motion,events,&count) && count==1 &&
            events[0].Event.MouseEvent.dwButtonState==MAKELONG(31,120) &&
            events[0].Event.MouseEvent.dwEventFlags==MOUSE_HWHEELED && !memcmp(&mouse,&saved,sizeof(mouse)));
        motion.dx=0;
        saved=mouse;motion.action=CONSOLE_MOUSE_LEAVE;
        NTVWM_EXE_TEST_CHECK(ntvwm_exe_mouse_input(&mouse,&motion,events,&count)==ERROR_INVALID_DATA && !count);
        NTVWM_EXE_TEST_CHECK(!memcmp(&mouse,&saved,sizeof(mouse)));
        motion.buttons=0;motion.width=motion.height=0;
        NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&mouse,&motion,events,&count) && count==1 && !mouse.visible);
        NTVWM_EXE_TEST_CHECK(!events[0].Event.MouseEvent.dwButtonState);
        NTVWM_EXE_TEST_CHECK(!ntvwm_exe_mouse_input(&mouse,&motion,events,&count) && !count);
    }
    printf("COMPAT-NATIVE-TEXT-FRAME checks=%u failures=%u\n",ntvwm_exe_test_checks,ntvwm_exe_test_failures);
    return ntvwm_exe_test_failures ? 1 : 0;
}
