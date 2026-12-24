#include "input_fixture.h"

static console_frame_mouse_input next(frontend_session *s)
{
    console_io_input wire;
    assert(receive_records(s,&wire,1)==1 && wire.type==CONSOLE_INPUT_FRAME_MOUSE);
    assert(console_frame_mouse_input_valid(&wire.event.frame));
    return wire.event.frame;
}

int main(void)
{
    frontend_session s={0};
    open_input(&s);
    kvm_types_text_frame text={.text_rows=25,.font_height=16};
    kvm_types_window_frame frame={.text=&text};
    s.frame=&frame;
    assert(!input_frame(&s,TRUE) && !s.input.inside && !s.input.count);
    text.text_columns=80;
    HANDLE ready=s.input_ready;
    s.input_ready=NULL;
    assert(input_frame(&s,TRUE)==ERROR_INVALID_HANDLE);
    assert(!s.input.inside && !s.input.count);
    s.input_ready=ready;
    assert(!input_frame(&s,TRUE) && s.input.inside);
    assert(next(&s).action==CONSOLE_MOUSE_ENTER);
    assert(!input_frame(&s,TRUE) && !s.input.count);
    kvm_types_input_event e={.type=KVM_TYPES_EVENT_MOUSE,.origin.identity=17};
    e.data.mouse.relative=TRUE;
    e.data.mouse.delta_x=INT_MIN;
    e.data.mouse.delta_y=INT_MAX;
    DWORD control=SHIFT_PRESSED|RIGHT_CTRL_PRESSED;
    s.input_ready=NULL;
    assert(input_event(&s,&e,TRUE,NULL,control)==ERROR_INVALID_HANDLE && !s.input.count);
    s.input_ready=ready;
    assert(!input_event(&s,&e,TRUE,NULL,control));
    console_frame_mouse_input p=next(&s);
    assert(p.dx==INT_MIN && p.dy==INT_MAX && !p.buttons);
    assert(p.width==640 && p.height==400 && p.control==control);
    e.data.mouse.delta_x=e.data.mouse.delta_y=0;
    e.data.mouse.buttons=LIB_MOUSE_BUTTON_RIGHT;
    assert(!input_event(&s,&e,TRUE,NULL,0));
    p=next(&s);
    assert(p.action==CONSOLE_MOUSE_MOVE && p.buttons==2 && !p.dx && !p.dy);
    assert(!input_reset(&s) && !next(&s).buttons);
    assert(!input_reset(&s));
    console_io_input wire;
    assert(!receive_records(&s,&wire,1));
    assert(!input_frame(&s,FALSE));
    assert(next(&s).action==CONSOLE_MOUSE_LEAVE);
    assert(!input_frame(&s,FALSE) && !s.input.count);
    kvm_types_window_graphics_frame graphics={.width=320,.height=200};
    frame=(kvm_types_window_frame){.graphics=&graphics};
    assert(!input_frame(&s,TRUE));
    p=next(&s);
    assert(p.action==CONSOLE_MOUSE_ENTER && p.width==320 && p.height==200);
    e.data.mouse.buttons=0;
    e.data.mouse.wheel_y=120;
    assert(!input_event(&s,&e,TRUE,NULL,0));
    p=next(&s);
    assert(p.action==CONSOLE_MOUSE_WHEEL && p.dy==120 && !p.dx);
    e.data.mouse.wheel_y=0;e.data.mouse.wheel_x=-120;
    assert(!input_event(&s,&e,TRUE,NULL,0));
    p=next(&s);
    assert(p.action==CONSOLE_MOUSE_WHEEL && p.dx==-120 && !p.dy);
    e.data.mouse.wheel_x=0;e.data.mouse.double_click=TRUE;e.data.mouse.buttons=31;
    assert(!input_event(&s,&e,TRUE,NULL,0));
    p=next(&s);
    assert(p.action==CONSOLE_MOUSE_DOUBLE && p.buttons==31);
    close_input(&s);
    puts("PASS DOS mouse converter: frame geometry, failed sink, reset, leave, re-entry, wheel and double click");
    return 0;
}
