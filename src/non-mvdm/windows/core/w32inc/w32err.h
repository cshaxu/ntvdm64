/*++

Copyright (c) 1985 - 1999, Microsoft Corporation

Module Name:

    w32err.h

Abstract:

    private header file for Win32 kernel mode driver to do error logging

--*/

#ifndef _W32ERR_
#define _W32ERR_

/*
 * Compile tags under a separate #define from DEBUG. That way,
 * we can pull tags from the checked build before release.
 *
 * NOTE: When removing DEBUGTAGS via this #define, be sure
 * to remove the DEBUGTAGS define in ntuser\kdexts\{kd|ntsd}\makefile.inc
 */
#undef DEBUGTAGS

VOID UserSetLastError(DWORD dwErrCode);

#define UserAssert(exp)
#define UserAssertMsg0(exp, msg)

#define UserVerify(exp)                                                 exp

#define VALIDATIONFNNAME(sz)
#define VALIDATIONFAIL(p) goto InvalidParameter;

#define VALIDATIONERROR(ret) \
InvalidParameter: \
    UserSetLastError(ERROR_INVALID_PARAMETER); \
    return ret;

/***************************************************************************\
* Tags
*
* Use tags to control "internal" debugging: output we don't want
* external users of a checked build to see and debug code we don't want
* external users to have to run.
*
* You control tag output in the debugger by using the "tag"
* extension in userkdx.dll or userexts.dll, or type 't' at a debug prompt.
*
* You can create your own tag by adding it to ntuser\inc\dbgtag.lst.
* If you need debug output while developing but don't want to check in the
* code using tags, use DBGTAG_Other as a generic tag, and remove the tag code
* when done.
*
* IsDbgTagEnabled() checks if a tag is enabled. Use this to control optional
* debugging features, for example in handtabl.c:
*
* #if DEBUGTAGS
*     \*
*      * Record where the object was marked for destruction.
*      *\
*     if (IsDbgTagEnabled(tagTrackLocks)) {
*         if (!(phe->bFlags & HANDLEF_DESTROY)) {
*             PVOID pfn1, pfn2;
*
*             RtlGetCallersAddress(&pfn1, &pfn2);
*             HMRecordLock(pfn1, pobj, ((PHEAD)pobj)->cLockObj, 0);
*         }
*     }
* #endif
*
* TAGMSG prints a message when a tag has printing or prompting
* enabled. Example in input.c:
*
*     TAGMSG5(tagSysPeek,
*             "%d pti %lx sets ptiSL %lx to pq %lx ; old ptiSL %lx\n",
*             where, ptiCurrent, ptiSysLock, pq, pq->ptiSysLock);
*
*
* Use DbgTagBreak() to break when a tag is enabled (and not just
* when prompting for that tag is enabled).
*
* Use GetDbgTag() and SetDbgTag to temporarily change the state of
* a tag. You should rarely if ever do this.
*
\***************************************************************************/

#define TAGMSG0(flags, szFmt)
#define TAGMSG1(flags, szFmt, p1)
#define TAGMSG2(flags, szFmt, p1, p2)
#define TAGMSG4(flags, szFmt, p1, p2, p3, p4)

#define DUMMYCALLINGTYPE 

#define FUNCLOG1(LogClass, retType, CallType, fnName, p1Type, p1)
#define FUNCLOG2(LogClass, retType, CallType, fnName, p1Type, p1, p2Type, p2)
#define FUNCLOG3(LogClass, retType, CallType, fnName, p1Type, p1, p2Type, p2, p3Type, p3)
#define FUNCLOG4(LogClass, retType, CallType, fnName, p1Type, p1, p2Type, p2, p3Type, p3, p4Type, p4) 
#define FUNCLOG5(LogClass, retType, CallType, fnName, p1Type, p1, p2Type, p2, p3Type, p3, p4Type, p4, p5Type, p5) 
#define FUNCLOG6(LogClass, retType, CallType, fnName, p1Type, p1, p2Type, p2, p3Type, p3, p4Type, p4, p5Type, p5, p6Type, p6) 
#define FUNCLOGVOID6(LogClass,  CallType, fnName, p1Type, p1, p2Type, p2, p3Type, p3, p4Type, p4, p5Type, p5, p6Type, p6) 

/*
 * Tag implementation declarations
 */

/*
 * W32 wide RIP and error setting flags
 */

/* shift amount to make RIP_LEVELBITS a 0-based index */
#define RIP_ERROR                   0x10000000
#define RIP_WARNING                 0x20000000
#define RIP_VERBOSE                 0x30000000

#define RIP_NONAME                  0x01000000

/* shift amount to make RIP_COMPBITS a 0-based index */

#define RIPERR0(idErr, flags, szFmt)                                    UserSetLastError(idErr)
#define RIPERR1(idErr, flags, szFmt, p1)                                UserSetLastError(idErr)
#define RIPERR3(idErr, flags, szFmt, p1, p2, p3)                        UserSetLastError(idErr)

#define RIPMSG0(flags, szFmt)
#define RIPMSG1(flags, szFmt, p1)
#define RIPMSG2(flags, szFmt, p1, p2)
#define RIPMSG3(flags, szFmt, p1, p2, p3)

ULONG _W32ExceptionHandler(NTSTATUS ExceptionCode);
#define W32ExceptionHandler(fSetLastError, ulflags)  \
        ((fSetLastError) ? _W32ExceptionHandler(GetExceptionCode()) : EXCEPTION_EXECUTE_HANDLER)

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

/*
 * Macros for manipulating flag fields. All work for multiple flags.
 */
#define TEST_FLAG(field, flag)                  ((field) & (flag))
#define SET_FLAG(field, flag)                   ((field) |= (flag))

/*
 * COPY_FLAG copies the value of flags from a source field
 * into a destination field.
 *
 * In the macro:
 * + "&flag" limits the outer xor operation to just the flag we're interested in.
 * + These are the results of the two xor operations:
 *
 * fieldDst    fieldSrc    inner xor   outer xor
 * 0           0           0           0
 * 0           1           1           1
 * 1           0           1           0
 * 1           1           0           1
 */
#define COPY_FLAG(fieldDst, fieldSrc, flag)     ((fieldDst) ^= ((fieldDst) ^ (fieldSrc)) & (flag))

/*
 * Define SET_OR_CLEAR_FLAG to do the following logically:
 *
 *  #define SET_OR_CLEAR_FLAG(field, flag, fset) ((fset) ? SET_FLAG(field, flag) : CLEAR_FLAG(field, flag))
 *
 * but with 5 fewer bytes.
 *
 * In the macro,
 * + "-!!(fset)" sets all bits in the source field to 1 if setting,
 *    0 if clearing.
 */
#define SET_OR_CLEAR_FLAG(field, flag, fset)    COPY_FLAG((field), -!!(fset), (flag))

// RIP flags and macros

#define RIPF_PROMPTONERROR              0x0001
#define RIPF_PRINTONERROR               0x0010
#define RIPF_PRINTONWARNING             0x0020

#define RIPF_DEFAULT                    ((WORD)(RIPF_PROMPTONERROR   |  \
                                                RIPF_PRINTONERROR    |  \
                                                RIPF_PRINTONWARNING))

/*
 * Provides zero'd memory so you don't have to create zero'd memory on the
 * stack. The zero'd memory should never be modified. Use the ZERO and PZERO
 * macros to access the memory to ensure it is zero before it is used.
 *
 * Feel free to add more fields to the union as you need them.
 */
typedef union tagALWAYSZERO
{
    BYTE    b;
    WORD    w;
    DWORD   dw;
    int     i;
    POINT   pt;
    POINTL  ptl;
    RECT    rc;
    RECTL   rcl;
    LARGE_INTEGER li;
} ALWAYSZERO;

#define ZERO(t)     ((*(t *)&gZero))

#endif // _W32ERR_
