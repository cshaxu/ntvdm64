#pragma once
#include "compat/include/console_video_buffer.h"
#include "lib-nxvm/lib/kvm-window/frame_interface.h"
DWORD frontend_window_decode_frame(const frontend_video *, kvm_window_frame_storage *);
