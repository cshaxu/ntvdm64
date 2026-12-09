# S23 remote API review

P82 continues file341 in the existing DIR order; P81 delivered340 files.
Original: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
Source/XPSP1/NT/base/mvdm/vdmredir/vrremote.c,
blob3b50d7fec734d4174cc452ce6381c617399f1f61.
[Exact local proof](s23-remote-points.json).

## Local layout recovery

X06441 and X06444-X06446 are standalone diagnostic-line compensations.
Restore original excluded-body line extents with the existing errors and blank
padding; retain the original guards. All selected nonblank/non-line-directive
source is unchanged, eight exclusions remain, and1214 retained original line
mappings match. Nonerror6points/18lines becomes2points/14lines (-4/-4).
Raw14points/40lines becomes10points/42lines because padding inside the excluded
bodies counts in raw comparison. This is not a functional adaptation increase.

## Remaining source question

X06442-X06443 replace original lines676-677's strcpy of a cast Unicode pointer
and add conversion-failure cleanup. NetWkstaGetInfo level100 returns
WKSTA_INFO_100.wki100_computername as LPWSTR. Original copying of L"AB" as
bytes stops at its first zero high byte and yields "A". The subsequent
RtlInitAnsiString/RtlAnsiStringToUnicodeString cannot recover that missing B.
Current WideCharToMultiByte uses CP_ACP before that ANSI consumer, keeps the
original buffer and frees the NetAPI allocation before handling failure.

The existing production-function fixture is
test/mvdm-host/vdmredir/remote_computer_name_test.c, selected by
test/integration/observation/verify-redirector-remote-name.ps1. It checks ASCII, non-ASCII,
capacity rejection and NetAPI failure with controlled providers, not a remote
server or guest. Its existing long-name rejection is an explicit boundary,
not proof that all valid computer names work. Final residual minimality review
and final-source verification remain outstanding; neither residual is admitted
to pending decisions yet. No new algorithm or guest change in this local step.

## Progress and delivery

Four points locally restored; two source points still being reviewed. Delivered
files remain340/429. Global local count2676points/39831lines;1340 non-guest,
797 byte-identical,1023 nonerror-identical,317different. Cumulative local
reduction5619points/7248lines. No build, publication or runtime pass is claimed
for P82. Finish this file before its applicable batch delivery.

## Completed file review

Actual VrRemoteApi fixture passes4/4 (ASCII, non-ASCII, capacity rejection,
NetAPI failure), with production RTL and controlled NetAPI/transport providers.
It confirms exactly one NetAPI free after successful allocation, no transport
on failed conversion, and unchanged error propagation. Original UTF16 cast
loses ASCII characters after the first; removing failure handling would pass
a failed, potentially unterminated conversion to RtlInitAnsiString. The existing
conditional send-buffer release is required by alloc_flag ownership established
by VrpPackSendBuffer before conversion. There is no shared error-cleanup label
to reuse without restructuring unrelated returns. The conversion retains the
consumer ACP contract; replacing it with an OEM conversion would change it.
Keep these two7-line differences pending owner decision. No new shim or state.
Long-name rejection is retained, not claimed corrected; remote transport and
guest network execution are not covered by this fixture. Four layout points
are restored locally. File341 is reviewed, not delivered. Initial reviewed
6451/7321,870remain; pending914,approved0. Last delivered file340/429.

## P82 final delivery

Cached full build0,dual26 hashes,Product8/8,remote-name4/4 and production
ABI compile passed. [Receipt](s23-p82-result.json) supersedes local delivery
status above.343/429 delivered; batch-9points/-10lines. Two residuals pending.
