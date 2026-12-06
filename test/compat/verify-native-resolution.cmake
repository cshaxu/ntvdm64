cmake_minimum_required(VERSION 3.20)

if(NOT DEFINED EXECUTABLE OR NOT DEFINED LOG_DIRECTORY)
  message(FATAL_ERROR "Set EXECUTABLE and LOG_DIRECTORY")
endif()
file(REAL_PATH "${EXECUTABLE}" executable)
get_filename_component(repo "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
file(REAL_PATH "${repo}/build" build)
get_filename_component(logs "${LOG_DIRECTORY}" ABSOLUTE BASE_DIR "${repo}")
get_filename_component(parent "${logs}" DIRECTORY)
file(REAL_PATH "${parent}" actual_parent)
string(TOLOWER "${build}" build_lower)
string(TOLOWER "${parent}" parent_lower)
string(TOLOWER "${actual_parent}" actual_lower)
cmake_path(IS_PREFIX build_lower "${actual_lower}" NORMALIZE inside_build)
file(RELATIVE_PATH relative "${build}" "${logs}")
if(NOT inside_build OR NOT parent_lower STREQUAL actual_lower OR NOT IS_DIRECTORY "${parent}"
    OR relative MATCHES "^([.]ninja|[.]ccache|[.]tools)(/|$)" OR EXISTS "${logs}" OR IS_SYMLINK "${logs}")
  message(FATAL_ERROR "Select a fresh log directory below build")
endif()
file(MAKE_DIRECTORY "${logs}")
set(controls present module EnterReaderModeHelper NtUserHideCursorNoCapture GdiGetCharDimensions
  QueryFontAssocStatus GdiGetCodePage GdiValidateHandle GetTextFaceAliasW GetCharWidthInfo
  SetLayoutWidth PolyPatBlt NtUserSetSystemTimer NtUserKillSystemTimer NtUserGetCPD NtUserSetWindowState
  NtUserClearWindowState NtUserAlterWindowStyle NtUserFillWindow NtUserGetControlColor NtUserDefSetText)
set(dialog present module NtUserCreateWindowEx NtUserZapActiveAndFocus NtUserSetThreadState
  NtUserSetDialogSystemMenu NtUserQueryWindow NtUserGetThreadState)
set(count 0)
foreach(group IN ITEMS controls dialog)
  foreach(symbol IN LISTS ${group})
    set(prefix "${logs}/${group}-${symbol}")
    execute_process(COMMAND "${executable}" "${group}" "${symbol}" TIMEOUT 30
      RESULT_VARIABLE exit OUTPUT_FILE "${prefix}.txt" ERROR_FILE "${prefix}.err.txt")
    file(WRITE "${prefix}.exit.txt" "${exit}\n")
    if(NOT exit STREQUAL "0")
      message(FATAL_ERROR "Resolver case failed: ${group}/${symbol} (${exit})")
    endif()
    math(EXPR count "${count}+1")
  endforeach()
endforeach()
file(SHA256 "${executable}" hash)
file(WRITE "${logs}/result.json"
  "{\"result\":\"pass\",\"cases\":${count},\"failures\":0,\"fixture_sha256\":\"${hash}\"}\n")
message(STATUS "PASS native resolution ${count} cases")
