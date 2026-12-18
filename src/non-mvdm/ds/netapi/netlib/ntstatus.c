/*++

Copyright (c) 1991  Microsoft Corporation

Module Name:

    NtStatus.c

Abstract:

    This module contains code to convert status code types.

Author:

    Rita Wong (ritaw) 01-Mar-1991

Revision History:

    03-Apr-1991 JohnRo
        Borrowed Rita's WsMapStatus routine to create NetpNtStatusToApiStatus.
    16-Apr-1991 JohnRo
        Include other header files for <netlibnt.h>.
    06-May-1991 JohnRo
        Avoid NET_API_FUNCTION for non-APIs.
    26-Jul-1991 CliffV
        Add the SAM status codes.
    06-Sep-1991 CliffV
        Added NetpApiStatusToNtStatus.
    02-Oct-1991 JohnRo
        Avoid STATUS_INVALID_CONNECTION duplicate warnings.
    05-Aug-1992 Madana
        Add new netlogon error codes.

--*/

//
// These must be included first:
//

#include <nt.h>              // IN, NTSTATUS, etc.
#include <windef.h>             // DWORD.
#include <lmcons.h>             // NET_API_STATUS.
#include <netlibnt.h>           // My prototype.

//
// These may be included in any order:
//

#include <debuglib.h>           // IF_DEBUG().
#include <lmerr.h>              // NERR_ and ERROR_ equates.
#include <netdebug.h>           // FORMAT_NTSTATUS, NetpKdPrint(()).
#include <ntstatus.h>           // STATUS_ equates.
#include <ntrtl.h>


NET_API_STATUS
NetpNtStatusToApiStatus (
    IN NTSTATUS NtStatus
    )

/*++

Routine Description:

    This function takes an NT status code and maps it to the appropriate
    LAN Man error code.

Arguments:

    NtStatus - Supplies the NT status.

Return Value:

    Returns the appropriate LAN Man error code for the NT status.

--*/
{
    NET_API_STATUS error;

    IF_DEBUG(NTSTATUS) {
        NetpKdPrint(( "   NT status is " FORMAT_NTSTATUS "\n", NtStatus ));
    }

    //
    // A small optimization for the most common case.
    //

    if ( NtStatus == STATUS_SUCCESS ) {
        return NERR_Success;
    }


    switch ( NtStatus ) {

        case STATUS_BUFFER_TOO_SMALL :
            return NERR_BufTooSmall;

        case STATUS_FILES_OPEN :
            return NERR_OpenFiles;

        case STATUS_CONNECTION_IN_USE :
            return NERR_DevInUse;

        case STATUS_INVALID_LOGON_HOURS :
            return NERR_InvalidLogonHours;

        case STATUS_INVALID_WORKSTATION :
            return NERR_InvalidWorkstation;

        case STATUS_PASSWORD_EXPIRED :
            return NERR_PasswordExpired;

        case STATUS_ACCOUNT_EXPIRED :
            return NERR_AccountExpired;

        case STATUS_REDIRECTOR_NOT_STARTED :
            return NERR_NetNotStarted;

        case STATUS_GROUP_EXISTS:
                return NERR_GroupExists;

        case STATUS_INTERNAL_DB_CORRUPTION:
                return NERR_InvalidDatabase;

        case STATUS_INVALID_ACCOUNT_NAME:
                return NERR_BadUsername;

        case STATUS_INVALID_DOMAIN_ROLE:
        case STATUS_INVALID_SERVER_STATE:
        case STATUS_BACKUP_CONTROLLER:
                return NERR_NotPrimary;

        case STATUS_INVALID_DOMAIN_STATE:
                return NERR_ACFNotLoaded;

        case STATUS_MEMBER_IN_GROUP:
                return NERR_UserInGroup;

        case STATUS_MEMBER_NOT_IN_GROUP:
                return NERR_UserNotInGroup;

        case STATUS_NONE_MAPPED:
        case STATUS_NO_SUCH_GROUP:
                return NERR_GroupNotFound;

        case STATUS_SPECIAL_GROUP:
        case STATUS_MEMBERS_PRIMARY_GROUP:
                return NERR_SpeGroupOp;

        case STATUS_USER_EXISTS:
                return NERR_UserExists;

        case STATUS_NO_SUCH_USER:
                return NERR_UserNotFound;

        case STATUS_PRIVILEGE_NOT_HELD:
                return ERROR_ACCESS_DENIED;

        case STATUS_LOGON_SERVER_CONFLICT:
                return NERR_LogonServerConflict;

        case STATUS_TIME_DIFFERENCE_AT_DC:
                return NERR_TimeDiffAtDC;

        case STATUS_SYNCHRONIZATION_REQUIRED:
                return NERR_SyncRequired;

        case STATUS_WRONG_PASSWORD_CORE:
                return NERR_BadPasswordCore;

        case STATUS_DOMAIN_CONTROLLER_NOT_FOUND:
                return NERR_DCNotFound;

        case STATUS_PASSWORD_RESTRICTION:
                return NERR_PasswordTooShort;

        case STATUS_ALREADY_DISCONNECTED:
                return NERR_Success;

        default:

            //
            // Use the system routine to do the mapping to ERROR_ codes.
            //


            error = RtlNtStatusToDosError( NtStatus );

            if ( error != (NET_API_STATUS)NtStatus ) {
                return error;
            }


            //
            // Could not map the NT status to anything appropriate.
            //
            return NERR_InternalError;
    }

} // NetpNtStatusToApiStatus
