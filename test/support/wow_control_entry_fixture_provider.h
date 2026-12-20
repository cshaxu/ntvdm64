#ifndef WOW_CONTROL_ENTRY_FIXTURE_PROVIDER_H
#define WOW_CONTROL_ENTRY_FIXTURE_PROVIDER_H
#include "compat/include/wow_edit_entry_bindings.h"
#include <winternl.h>
#include "wow_user_client_view_layout.h"
static const wow_control_entry_provider fixture_control_entry_provider = {
    FNID_BUTTON, FNID_EDIT, FNID_COMBOBOX, FNID_LISTBOX, FNID_COMBOLISTBOX
};
#endif
