#pragma once
#include "window_input_queue.h"
#include "lib-nxvm/lib/kvm-window/window_interface.h"

typedef struct frontend_window_controller frontend_window_controller;
typedef enum frontend_display_mode { FRONTEND_DISPLAY_CONSOLE, FRONTEND_DISPLAY_WINDOW } frontend_display_mode;
typedef struct frontend_window_callbacks {
    void *context;
    lib_bool (*input)(void *,const frontend_window_input *);
    DWORD (*route)(void *,BOOL,BOOL);
} frontend_window_callbacks;
DWORD frontend_window_create(frontend_window_controller **,const frontend_window_callbacks *,const char *);
DWORD frontend_window_destroy(frontend_window_controller *);
HANDLE frontend_window_wake(frontend_window_controller *);
DWORD frontend_window_poll(frontend_window_controller *);
DWORD frontend_window_modal(frontend_window_controller *,BOOL,DWORD);
DWORD frontend_window_suspend_input(frontend_window_controller *,BOOL);
DWORD frontend_window_select(frontend_window_controller *,frontend_display_mode);
DWORD frontend_window_set_title(frontend_window_controller *,const char *);
kvm_window_frame_storage *frontend_window_writer(frontend_window_controller *);
DWORD frontend_window_present(frontend_window_controller *,BOOL);
DWORD frontend_window_clear(frontend_window_controller *);
BOOL frontend_window_visible(const frontend_window_controller *);
BOOL frontend_window_graphics_visible(const frontend_window_controller *);
frontend_display_mode frontend_window_mode(const frontend_window_controller *);
