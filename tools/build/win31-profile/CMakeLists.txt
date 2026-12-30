cmake_minimum_required(VERSION 3.25)
project(ntvdm_win31_profile LANGUAGES NONE)
get_filename_component(NTVDM_REPO "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
string(LENGTH "${NTVDM_WIN31_INSTALL}" path_length)
if(NOT NTVDM_WIN31_INSTALL MATCHES "^[A-Za-z]:[\\/][A-Za-z0-9_ .:/\\-]+$" OR path_length GREATER 100)
  message(FATAL_ERROR "Invalid short ASCII Win31 fixture installation path")
endif()
include("../StageDos.cmake")
set(directory "${CMAKE_BINARY_DIR}/guest-probes/win31-profile")
stage_dos(children "${NTVDM_WIN31_INSTALL}" "${directory}"
  SCHED.COM FULLKEY.COM ROUNDKEY.COM RUNA.COM RUNB.COM
  ROUND.EXE ROUND30.EXE ROUNDTRACE.EXE ROUNDWAIT.EXE PROMPT.EXE MOUSE.EXE
  PAIR.EXE SCHEDULE.EXE INTERACT.EXE)
configure_file("${NTVDM_REPO}/assets/test/win16/BOOT30.EXE" "${directory}/BOOT30.EXE" COPYONLY)
configure_file("${NTVDM_REPO}/assets/test/win16/AUDIO.MID" "${directory}/AUDIO.MID" COPYONLY)
stage_dos(audio "${NTVDM_WIN31_INSTALL}" "${directory}" MIDIOK.EXE)
add_custom_target(win31-audio DEPENDS ${audio})
add_custom_target(win31-profile DEPENDS ${children} ${audio})
