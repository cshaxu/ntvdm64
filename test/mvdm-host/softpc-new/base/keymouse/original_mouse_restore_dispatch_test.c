/* Production cursor bodies; only VGA state, memory and graphics restorers are mocked. */
#define main original_text_cursor_tests
#include "original_mouse_text_cursor_test.c"
#undef main
#define LOCAL static
#define NTVDM 1
#define CPU_40_STYLE 1
#define EGG 1
#define VGG 1
#define FALSE 0
#define EGA 1
#define VGA 2
#define MOUSE_TEXT_CURSOR_TYPE_SOFTWARE 0
#define vd_video_mode 0x449
#define in_text_mode() (mvdm_host_keymouse_test_bios_mode < 4 || mvdm_host_keymouse_test_bios_mode == 7)
#define alpha_num_mode() in_text_mode()
#define is_it_text() mvdm_host_keymouse_test_hardware_text
#define jap_mouse (!is_it_text() && (sas_hw_at(vd_video_mode) != Currently_emulated_video_mode) && alpha_num_mode())
typedef unsigned char UTINY;
static int cursor_EM_disabled, mvdm_host_keymouse_test_text_cursor_type, mvdm_host_keymouse_test_video_adapter=VGA;
static int mvdm_host_keymouse_test_hardware_text=1, mvdm_host_keymouse_test_bios_mode=3, Currently_emulated_video_mode=0x67;
static unsigned mvdm_host_keymouse_test_ega_restores, mvdm_host_keymouse_test_vga_restores, mvdm_host_keymouse_test_cga_restores, mvdm_host_keymouse_test_other_restores;
static unsigned char sas_hw_at(unsigned address) { assert(address==vd_video_mode); return (unsigned char)mvdm_host_keymouse_test_bios_mode; }
static void EGA_graphics_cursor_undisplay(void) { ++mvdm_host_keymouse_test_ega_restores; }
static void VGA_graphics_cursor_undisplay(void) { ++mvdm_host_keymouse_test_vga_restores; }
static void graphics_cursor_undisplay(void) { ++mvdm_host_keymouse_test_cga_restores; }
static void mvdm_host_keymouse_test_hardware_text_cursor_undisplay(void) { ++mvdm_host_keymouse_test_other_restores; }
#include "original_mouse_restore_dispatch.h"
#define IFN1(t,x) (t x)
#define MOUSE_CURSOR_DISPLAYED 0
static int cursor_flag;
static void cursor_display(void) { assert(0); }
#include "original_mouse_route.h"
int main(void)
{
    const unsigned slot=163, other=2163;
    original_text_cursor_tests();
    memset(mvdm_host_keymouse_test_cells,0,sizeof(mvdm_host_keymouse_test_cells)); mvdm_host_keymouse_test_writes=0;
    black_hole=(MOUSE_AREA){{-16,-16},{-8,-8}};
    software_text_cursor.screen=0xffff; software_text_cursor.cursor=0x7700;
    cursor_status.position=(mvdm_host_keymouse_test_point_value){24,16}; mvdm_host_keymouse_test_video_offset=0;
    mvdm_host_keymouse_test_cells[slot]=0x0741; mvdm_host_keymouse_test_cells[other]=0x1f42;
    software_text_cursor_display();
    assert(mvdm_host_keymouse_test_cells[slot]==0x7041 && save_area_in_use);
    mouse_pointer_route_changed(FALSE);
    { unsigned previous=mvdm_host_keymouse_test_writes; mouse_pointer_route_changed(FALSE); assert(mvdm_host_keymouse_test_writes==previous); }
    assert(mvdm_host_keymouse_test_cells[slot]==0x0741 && !save_area_in_use && mvdm_host_keymouse_test_ega_restores==0);
    software_text_cursor_display(); mvdm_host_keymouse_test_hardware_text=0;
    cursor_undisplay();
    assert(mvdm_host_keymouse_test_cells[slot]==0x0741 && !save_area_in_use && mvdm_host_keymouse_test_ega_restores==0);
    mvdm_host_keymouse_test_hardware_text=1; software_text_cursor_display(); mvdm_host_keymouse_test_video_offset=4000;
    cursor_undisplay();
    assert(mvdm_host_keymouse_test_cells[slot]==0x0741 && mvdm_host_keymouse_test_cells[other]==0x1f42);
    { unsigned previous=mvdm_host_keymouse_test_writes; cursor_undisplay(); assert(mvdm_host_keymouse_test_writes==previous); }
    /* Existing graphics ownership remains on the graphics branch. */
    save_area_in_use=1; saved_cursor_kind=MOUSE_SAVED_EGA; mvdm_host_keymouse_test_hardware_text=1;
    cursor_undisplay();
    assert(mvdm_host_keymouse_test_ega_restores==1 && !mvdm_host_keymouse_test_vga_restores && !mvdm_host_keymouse_test_cga_restores && mvdm_host_keymouse_test_other_restores==0 && !save_area_in_use);
    save_area_in_use=1; saved_cursor_kind=MOUSE_SAVED_VGA; cursor_undisplay();
    assert(mvdm_host_keymouse_test_vga_restores==1 && !mvdm_host_keymouse_test_cga_restores && !mvdm_host_keymouse_test_other_restores && !save_area_in_use);
    save_area_in_use=1; saved_cursor_kind=MOUSE_SAVED_CGA; cursor_undisplay();
    assert(mvdm_host_keymouse_test_vga_restores==1 && mvdm_host_keymouse_test_cga_restores==1 && !mvdm_host_keymouse_test_other_restores && !save_area_in_use);
    save_area_in_use=1; saved_cursor_kind=MOUSE_SAVED_EGA; cursor_EM_disabled=1;
    cursor_undisplay();
    assert(save_area_in_use && mvdm_host_keymouse_test_ega_restores==1);
    cursor_EM_disabled=0;
    cursor_undisplay(); cursor_undisplay();
    assert(!save_area_in_use && mvdm_host_keymouse_test_ega_restores==2);
    puts("PASS saved text owner: graphics transition, page transition, single consumption; graphics dispatch retained");
    return 0;
}
