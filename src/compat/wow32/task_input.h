#pragma once
#include "wow_user_failure.h"
struct wow_task_order_thread { DWORD id,task,version; struct wow_task_order_thread *next; };
typedef struct wow_task_order_thread Task;

/* The existing task list is also a spanning path of shared USER input queues.
 * Call only while holding the worker's execution lock. Each adjacent pair
 * owns exactly one attachment, independent of application-created references. */
static BOOL join_input(Task **head,Task *node)
{
    for(Task *p=*head;p;p=p->next)if(p==node)return TRUE;
    if(*head&&!AttachThreadInput(node->id,(*head)->id,TRUE))return FALSE;
    node->next=*head;
    *head=node;
    return TRUE;
}
static BOOL leave_input(Task **head,Task *node)
{
    Task *prior=NULL;
    while(*head&&*head!=node){prior=*head;head=&prior->next;}
    if(!*head)return TRUE;
    Task *next=node->next;
    if(prior&&next&&!AttachThreadInput(prior->id,next->id,TRUE))return FALSE;
    if((prior&&!AttachThreadInput(prior->id,node->id,FALSE))||
       (next&&!AttachThreadInput(node->id,next->id,FALSE)))
        wow_user_native_call_failed("input-native-detach",GetLastError());
    *head=next;
    node->next=NULL;
    return TRUE;
}
