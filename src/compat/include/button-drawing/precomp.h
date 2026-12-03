#ifndef WOW_BUTTON_DRAWING_PRECOMP_H
#define WOW_BUTTON_DRAWING_PRECOMP_H
#include "wow_button_lifetime.h"
#include "wow_edit_entry_bindings.h"
#include "compat/include/wow_user_client_view_layout.h"
/* The original helper is separately composed for the Button invocation.
 * DrawState has its own atlas, even when it encloses this invocation. */
#define gpsi wow_button_current_context()
#define NtUserBitBltSysBmp wow_button_atlas_blit
#define BitBltSysBmp wow_button_BitBltSysBmp
#endif
