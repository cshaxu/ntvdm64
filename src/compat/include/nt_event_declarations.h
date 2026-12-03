/* Shared original ntdef.h/ntexapi.h event ABI declarations.
 * Native event objects retain this ABI; no event policy is implemented. */
#ifndef OPENNT_EVENT_DECLARATIONS_H
#define OPENNT_EVENT_DECLARATIONS_H
typedef enum _EVENT_TYPE { NotificationEvent, SynchronizationEvent } EVENT_TYPE;
#endif
