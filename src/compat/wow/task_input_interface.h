#pragma once
#include "wow_user_failure_interface.h"
typedef struct compat_wow_task_order_thread Task;
struct compat_wow_task_order_thread { DWORD id,task,version; Task *next; HOOKPROC idle; };

static BOOL compat_wow_join_input(Task **list, Task *added) {
    Task *first = *list;
    for (Task *t = first; t; t = t->next)
        if (t == added) return TRUE;
    if (first && !AttachThreadInput(added->id,first->id,TRUE)) return FALSE;
    added->next = first;
    *list = added;
    return TRUE;
}
static BOOL compat_wow_leave_input(Task **list, Task *removed) {
    Task *left = NULL;
    for (Task *t = *list; t; left = t, t = t->next) {
        if (t != removed) continue;
        Task *right = t->next;
        /* Keep the remaining queues connected before dropping either edge. */
        if (left && right && !AttachThreadInput(left->id,right->id,TRUE)) return FALSE;
        if (left && !AttachThreadInput(left->id,t->id,FALSE))
            compat_wow_user_native_call_failed("input-native-detach",GetLastError());
        if (right && !AttachThreadInput(t->id,right->id,FALSE))
            compat_wow_user_native_call_failed("input-native-detach",GetLastError());
        if (left) left->next = right;
        else *list = right;
        t->next = NULL;
        break;
    }
    return TRUE;
}
