/****************************** Module Header ******************************\
* Module Name: queue.c
*
* Copyright (c) 1985 - 1999, Microsoft Corporation
*
* This module contains the low-level code for working with the Q structure.
*
* History:
* 12-02-90 DavidPe      Created.
* 02-06-91 IanJa        HWND revalidation added
\***************************************************************************/

#define WOW_ORIGINAL_TASK_ORDER
#include "wow_task_order_bindings.h"
#include "wow_user_exception_filter.h"
#undef InitiateShutdown
#include "userk.h"
#include "wow_task_init_bindings.h"
#pragma hdrstop

/***************************************************************************\
* zzzInitTask -- called by WOW startup for each app
*
*
* History:
* 02-21-91 MikeHar  Created.
* 02-23-92 MattFe   Altered for WOW
* 09-03-97 DaveHart WOW supplies compat flags, we tell it about setup apps.
\***************************************************************************/
NTSTATUS zzzInitTask(
    UINT dwExpWinVer,
    DWORD dwAppCompatFlags,
    DWORD dwUserWOWCompatFlags,
    PUNICODE_STRING pstrModName,
    PUNICODE_STRING pstrBaseFileName,
    DWORD hTaskWow,
    DWORD dwHotkey,
    DWORD idTask,
    DWORD dwX,
    DWORD dwY,
    DWORD dwXSize,
    DWORD dwYSize)
{
    PTHREADINFO ptiCurrent;
    PTDB ptdb;
    PPROCESSINFO ppi;

    ptiCurrent = PtiCurrent();
    ppi = ptiCurrent->ppi;

    /*
     * Set the real name of the module. (Instead of 'NTVDM')
     * We've already probed pstrModName->Buffer for Length+sizeof(WCHAR) so
     * we can copy the UNICODE_NULL terminator as well.
     */
    if (ptiCurrent->pstrAppName != NULL) {
        UserFreePool(ptiCurrent->pstrAppName);
    }
    ptiCurrent->pstrAppName = UserAllocPoolWithQuota(sizeof(UNICODE_STRING) +
            pstrModName->Length + sizeof(WCHAR), TAG_TEXT);
    if (ptiCurrent->pstrAppName != NULL) {
        ptiCurrent->pstrAppName->Buffer = (PWCHAR)(ptiCurrent->pstrAppName + 1);
        try {
            RtlCopyMemory(ptiCurrent->pstrAppName->Buffer, pstrModName->Buffer,
                    pstrModName->Length);
            ptiCurrent->pstrAppName->Buffer[pstrModName->Length / sizeof(WCHAR)] = 0;
        } except (W32ExceptionHandler(FALSE, RIP_WARNING)) {
            UserFreePool(ptiCurrent->pstrAppName);
            ptiCurrent->pstrAppName = NULL;
            return STATUS_OBJECT_NAME_INVALID;
        }
        ptiCurrent->pstrAppName->MaximumLength = pstrModName->Length + sizeof(WCHAR);
        ptiCurrent->pstrAppName->Length = pstrModName->Length;
    } else
        return STATUS_OBJECT_NAME_INVALID;

    /*
     * Alloc and Link in new task into the task list
     */

    if ((ptdb = (PTDB)UserAllocPoolWithQuota(sizeof(TDB), TAG_WOWTDB)) == NULL)
        return STATUS_NO_MEMORY;

    ptiCurrent->ptdb = ptdb;

    /*
     * Save away the 16 bit task handle: we use this later when calling
     * wow back to close a WOW task.
     */
    ptdb->hTaskWow = LOWORD(hTaskWow);

    ptiCurrent->dwCompatFlags = dwAppCompatFlags;
    ptiCurrent->pClientInfo->dwCompatFlags = dwAppCompatFlags;

    UserAssert(ptiCurrent->ppi->ptiList);

    dwUserWOWCompatFlags &= COMPATFLAGS2_FORWOW;
    ptiCurrent->dwCompatFlags2 = dwUserWOWCompatFlags;
    ptiCurrent->pClientInfo->dwCompatFlags2 = dwUserWOWCompatFlags;

    /*
     * HIWORD: != 0 if wants proportional font
     * LOWORD: Expected windows version (3.00 [300], 3.10 [30A], etc)
     */
    ptiCurrent->dwExpWinVer = dwExpWinVer;
    ptiCurrent->pClientInfo->dwExpWinVer = dwExpWinVer;
    /*
     * Set the flags to say this is a TIF_MEOW
     * queues!
     */

    if(hTaskWow & HTW_ISMEOW) {
       ptiCurrent->TIF_flags |= TIF_MEOW;
    }

    if(hTaskWow & HTW_IS16BIT) {
       ptiCurrent->TIF_flags |= TIF_16BIT | TIF_FIRSTIDLE;
    }
    else {
       ptiCurrent->pClientInfo->dwTIFlags |= ptiCurrent->TIF_flags;
    }

    if(hTaskWow & HTW_IS16BIT) {
        if (idTask) {
            ptiCurrent->TIF_flags |= TIF_SHAREDWOW;
        }
        ptiCurrent->pClientInfo->dwTIFlags |= ptiCurrent->TIF_flags;

        /*
         * We need this thread to share the queue of other win16 apps.
         * If we're journalling, all apps are sharing a queue, so we wouldn't
         * want to interrupt that - so only cause queue recalculation
         * if we aren't journalling.
         */
        if (!FJOURNALRECORD() && !FJOURNALPLAYBACK())
            zzzReattachThreads(FALSE);

        /*
         * Setup the app start cursor for 5 second timeout.
         */
        zzzCalcStartCursorHide((PW32PROCESS)ppi, 5000);

        /*
         * Mark this guy and add him to the global task list so he can run.
         */
        #define NORMAL_PRIORITY_TASK 10

        /*
         * To be Compatible it super important that the new task run immediately
         * Set its priority accordingly. No other task should ever be set to
         * CREATION priority
         */
        ptdb->nPriority = NORMAL_PRIORITY_TASK;
        ptdb->nEvents = 0;
        ptdb->pti = ptiCurrent;
        ptdb->ptdbNext = NULL;

        InsertTask(ppi, ptdb);

        /*
         * Force this new task to be the active task (WOW will ensure the
         * currently running task does a Yield which will put it into the
         * non preemptive scheduler.
         */
        ppi->pwpi->ptiScheduled = ptiCurrent;
        ppi->pwpi->CSLockCount = -1;

        EnterWowCritSect(ptiCurrent, ppi->pwpi);

        /*
         * ensure app gets focus
         */
        zzzShowStartGlass(10000);
    }

    return STATUS_SUCCESS;
}

/***************************************************************************\
* zzzShowStartGlass
*
* This routine is called by WOW when first starting or when starting an
* additional WOW app.
*
* 12-07-92 ScottLu      Created.
\***************************************************************************/
VOID zzzShowStartGlass(
    DWORD dwTimeout)
{
    PPROCESSINFO ppi;

    /*
     * If this is the first call to zzzShowStartGlass(), then the
     * W32PF_ALLOWFOREGROUNDACTIVATE bit has already been set in the process
     * info - we don't want to set it again because it may have been
     * purposefully cleared when the user hit a key or mouse clicked.
     */
    ppi = PpiCurrent();
    if (ppi->W32PF_Flags & W32PF_SHOWSTARTGLASSCALLED) {
        /*
         * Allow this wow app to come to the foreground. This'll be cancelled
         * if the user mouse clicks or hits any keys.
         */
        SET_PUDF(PUDF_ALLOWFOREGROUNDACTIVATE);
        TAGMSG0(DBGTAG_FOREGROUND, "zzzShowStartGlass set PUDF");
        ppi->W32PF_Flags |= W32PF_ALLOWFOREGROUNDACTIVATE;
        TAGMSG1(DBGTAG_FOREGROUND, "zzzShowStartGlass set W32PF %#p", ppi);
}
    ppi->W32PF_Flags |= W32PF_SHOWSTARTGLASSCALLED;

    /*
     * Show the start glass cursor for this much longer.
     */
    zzzCalcStartCursorHide((PW32PROCESS)ppi, dwTimeout);
}
