#ifndef NTVWM_PRESENTATION_H
#define NTVWM_PRESENTATION_H
#include <windows.h>
#include "compat/include/console_io.h"
typedef struct ntvwm_presentation ntvwm_presentation;
/* Borrow authenticated pipe/frontend/stop references for this endpoint's
 * lifetime. One serialized request stream; close only after users join. */
DWORD ntvwm_presentation_open(HANDLE pipe,HANDLE frontend,HANDLE stop,DWORD generation,
    ntvwm_presentation **);
void ntvwm_presentation_close(ntvwm_presentation *);
/* Capture the actual active Console buffer. The supplied backend font state
 * is unchanged; geometry changes return ERROR_RETRY, not a partial frame. */
DWORD ntvwm_presentation_capture(ntvwm_presentation *,const console_text_style *);
/* Transfer one bounded frontend batch to the real Console. Accepted is not
 * consumed; a failed/partial transfer is never replayed. No implicit activation. */
DWORD ntvwm_presentation_input(ntvwm_presentation *,HANDLE input,DWORD *accepted);
/* Caller serializes all execution edges, input and acquisition with the
 * membership lock. Begin imports the frontend before admitting a writer. */
DWORD ntvwm_presentation_begin(ntvwm_presentation *,HANDLE output);
DWORD ntvwm_presentation_end(ntvwm_presentation *,const console_text_style *);
/* Confirm current output while retaining input ownership and publication. */
DWORD ntvwm_presentation_flush(ntvwm_presentation *,const console_text_style *);
#endif
