#ifndef WOW_GDI_LIFETIME_H
#define WOW_GDI_LIFETIME_H
#include "wow_gdi_alias.h"
/* Native destruction boundary for the original WOW thunk translation units. */
#define DeleteObject mvdm_wow_gdi_delete_object
#define DeleteDC mvdm_wow_gdi_delete_dc
#define CloseMetaFile mvdm_wow_gdi_close_metafile
#endif
