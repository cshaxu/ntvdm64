#include "input_fixture.h"

static compat_console_frame_mouse_input ntcon_exe_test_next(ntcon_exe_frontend_session *s)
{
    compat_console_io_input wire;
    assert(ntcon_exe_test_receive_records(s,&wire,1)==1 && wire.type==COMPAT_CONSOLE_INPUT_FRAME_MOUSE);
    assert(compat_console_frame_mouse_input_valid(&wire.event.frame));
    return wire.event.frame;
}

static void ntcon_exe_test_console_drag(ntcon_exe_frontend_session *s)
{
    s->grid.view=(SMALL_RECT){3,7,82,31};
    kvm_types_input_event e={.type=KVM_TYPES_EVENT_MOUSE};
    e.data.mouse.cell_valid=TRUE;
    e.data.mouse.absolute_x=79;
    e.data.mouse.absolute_y=24;
    e.data.mouse.buttons=3;
    compat_console_io_input r;
    assert(!ntcon_exe_input_event(s,&e,FALSE,NULL,0));
    assert(ntcon_exe_test_receive_records(s,&r,1)==1 && r.type==MOUSE_EVENT && r.event.mouse.buttons==3);
    assert(r.event.mouse.x==82 && r.event.mouse.y==31);
    /* Drag beyond the projected page. Keep releases, never forward invalid cells. */
    e.data.mouse.absolute_x=80;
    assert(!ntcon_exe_input_event(s,&e,FALSE,NULL,0) && !s->input.count);
    e.data.mouse.wheel_y=120;
    e.data.mouse.buttons=1;
    assert(!ntcon_exe_input_event(s,&e,FALSE,NULL,0));
    assert(ntcon_exe_test_receive_records(s,&r,1)==1 && r.event.mouse.buttons==1 && !r.event.mouse.flags);
    assert(r.event.mouse.x==82 && r.event.mouse.y==31);
    e.data.mouse.absolute_x=0;
    e.data.mouse.absolute_y=25;
    e.data.mouse.buttons=0;
    assert(!ntcon_exe_input_event(s,&e,FALSE,NULL,0));
    assert(ntcon_exe_test_receive_records(s,&r,1)==1 && !r.event.mouse.buttons && !r.event.mouse.flags);
    assert(r.event.mouse.x==82 && r.event.mouse.y==31);
    /* A press starting outside is not a new click on re-entry. */
    e.data.mouse.buttons=3;
    assert(!ntcon_exe_input_event(s,&e,FALSE,NULL,0) && !s->input.count);
    e.data.mouse.wheel_y=0;
    e.data.mouse.absolute_y=0;
    assert(!ntcon_exe_input_event(s,&e,FALSE,NULL,0));
    assert(ntcon_exe_test_receive_records(s,&r,1)==1 && !r.event.mouse.buttons && r.event.mouse.flags==MOUSE_MOVED);
    assert(r.event.mouse.x==3 && r.event.mouse.y==7);
    e.data.mouse.buttons=0;
    assert(!ntcon_exe_input_event(s,&e,FALSE,NULL,0));
    assert(ntcon_exe_test_receive_records(s,&r,1)==1 && !r.event.mouse.buttons);
    e.data.mouse.buttons=3;
    assert(!ntcon_exe_input_event(s,&e,FALSE,NULL,0));
    assert(ntcon_exe_test_receive_records(s,&r,1)==1 && r.event.mouse.buttons==3);
    e.data.mouse.absolute_x=-1;
    e.data.mouse.buttons=0;
    assert(!ntcon_exe_input_event(s,&e,FALSE,NULL,0));
    assert(ntcon_exe_test_receive_records(s,&r,1)==1 && !r.event.mouse.buttons && !r.event.mouse.flags);
    assert(r.event.mouse.x==3 && r.event.mouse.y==7);
    assert(!ntcon_exe_input_reset(s) && !s->input.count);
}

int main(void)
{
    ntcon_exe_frontend_session s={0};
    ntcon_exe_test_open_input(&s);
    ntcon_exe_test_console_drag(&s);
    kvm_types_text_frame text={.text_rows=25,.font_height=16};
    kvm_types_window_frame frame={.text=&text};
    s.frame=&frame;
    assert(!ntcon_exe_input_frame(&s,TRUE) && !s.input.inside && !s.input.count);
    text.text_columns=80;
    HANDLE ready=s.input_ready;
    s.input_ready=NULL;
    assert(ntcon_exe_input_frame(&s,TRUE)==ERROR_INVALID_HANDLE);
    assert(!s.input.inside && !s.input.count);
    s.input_ready=ready;
    assert(!ntcon_exe_input_frame(&s,TRUE) && s.input.inside);
    assert(ntcon_exe_test_next(&s).action==CONSOLE_MOUSE_ENTER);
    assert(!ntcon_exe_input_frame(&s,TRUE) && !s.input.count);
    kvm_types_input_event e={.type=KVM_TYPES_EVENT_MOUSE,.origin.identity=17};
    e.data.mouse.relative=TRUE;
    e.data.mouse.delta_x=INT_MIN;
    e.data.mouse.delta_y=INT_MAX;
    DWORD control=SHIFT_PRESSED|RIGHT_CTRL_PRESSED;
    s.input_ready=NULL;
    assert(ntcon_exe_input_event(&s,&e,TRUE,NULL,control)==ERROR_INVALID_HANDLE && !s.input.count);
    s.input_ready=ready;
    assert(!ntcon_exe_input_event(&s,&e,TRUE,NULL,control));
    compat_console_frame_mouse_input p=ntcon_exe_test_next(&s);
    assert(p.dx==INT_MIN && p.dy==INT_MAX && !p.buttons);
    assert(p.width==640 && p.height==400 && p.control==control);
    e.data.mouse.delta_x=e.data.mouse.delta_y=0;
    e.data.mouse.buttons=LIB_MOUSE_BUTTON_RIGHT;
    assert(!ntcon_exe_input_event(&s,&e,TRUE,NULL,0));
    p=ntcon_exe_test_next(&s);
    assert(p.action==COMPAT_CONSOLE_MOUSE_MOVE && p.buttons==2 && !p.dx && !p.dy);
    assert(!ntcon_exe_input_reset(&s) && !ntcon_exe_test_next(&s).buttons);
    assert(!ntcon_exe_input_reset(&s));
    compat_console_io_input wire;
    assert(!ntcon_exe_test_receive_records(&s,&wire,1));
    assert(!ntcon_exe_input_frame(&s,FALSE));
    assert(ntcon_exe_test_next(&s).action==CONSOLE_MOUSE_LEAVE);
    assert(!ntcon_exe_input_frame(&s,FALSE) && !s.input.count);
    kvm_types_window_graphics_frame graphics={.width=320,.height=200};
    frame=(kvm_types_window_frame){.graphics=&graphics};
    assert(!ntcon_exe_input_frame(&s,TRUE));
    p=ntcon_exe_test_next(&s);
    assert(p.action==CONSOLE_MOUSE_ENTER && p.width==320 && p.height==200);
    e.data.mouse.buttons=0;
    e.data.mouse.wheel_y=120;
    assert(!ntcon_exe_input_event(&s,&e,TRUE,NULL,0));
    p=ntcon_exe_test_next(&s);
    assert(p.action==COMPAT_CONSOLE_MOUSE_WHEEL && p.dy==120 && !p.dx);
    e.data.mouse.wheel_y=0;e.data.mouse.wheel_x=-120;
    assert(!ntcon_exe_input_event(&s,&e,TRUE,NULL,0));
    p=ntcon_exe_test_next(&s);
    assert(p.action==COMPAT_CONSOLE_MOUSE_WHEEL && p.dx==-120 && !p.dy);
    e.data.mouse.wheel_x=0;e.data.mouse.double_click=TRUE;e.data.mouse.buttons=31;
    assert(!ntcon_exe_input_event(&s,&e,TRUE,NULL,0));
    p=ntcon_exe_test_next(&s);
    assert(p.action==COMPAT_CONSOLE_MOUSE_DOUBLE && p.buttons==31);
    ntcon_exe_test_close_input(&s);
    puts("PASS DOS mouse converter: frame geometry, failed sink, reset, leave, re-entry, wheel and double click");
    return 0;
}
