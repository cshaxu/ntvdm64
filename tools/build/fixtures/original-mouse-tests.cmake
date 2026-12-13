if(NOT NTVDM_ARCH STREQUAL "x86")
  return()
endif()

set(mouse_io "${NTVDM_REPO}/src/mvdm-host/softpc.new/base/keymouse/mouse_io.c")
set(host_mouse "${NTVDM_REPO}/src/mvdm-host/softpc.new/host/src/nt_mouse.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${mouse_io}")
file(READ "${mouse_io}" mouse_text)
string(REPLACE "\r\n" "\n" mouse_text "${mouse_text}")

# These legacy IFN0 bodies use column-zero closing braces.
function(mouse_io_body output signature)
  string(FIND "${mouse_text}" "\n${signature}\n" begin)
  string(FIND "${mouse_text}" "\n${signature}\n" last REVERSE)
  if(begin LESS 0 OR NOT begin EQUAL last)
    message(FATAL_ERROR "Missing or ambiguous mouse body: ${signature}")
  endif()
  math(EXPR begin "${begin} + 1")
  string(SUBSTRING "${mouse_text}" ${begin} -1 tail)
  string(LENGTH "${signature}" signature_length)
  string(SUBSTRING "${tail}" ${signature_length} -1 after_signature)
  if(NOT after_signature MATCHES "^[ \t\n]*\\{")
    message(FATAL_ERROR "Missing opening brace for mouse body: ${signature}")
  endif()
  string(FIND "${tail}" "\n}" end)
  if(end LESS 0)
    message(FATAL_ERROR "Missing mouse body terminator: ${signature}")
  endif()
  math(EXPR length "${end} + 2")
  string(SUBSTRING "${tail}" 0 ${length} body)
  set(${output} "${body}" PARENT_SCOPE)
endfunction()

mouse_io_body(entry "void mouse_io_interrupt()")
mouse_io_body(ega "void LOCAL EGA_graphics_cursor_display IFN0()")
mouse_io_body(restore "LOCAL void cursor_undisplay IFN0()")
mouse_io_body(show "GLOBAL void software_text_cursor_display IFN0()")
mouse_io_body(hide "GLOBAL void software_text_cursor_undisplay IFN0()")
string(REPLACE "void LOCAL" "LOCAL void" ega "${ega}")
string(REGEX MATCH "\n#define jap_mouse [^\n]+" mode "${mouse_text}")
if(NOT mode)
  message(FATAL_ERROR "Missing current mouse painter predicate")
endif()
file(STRINGS "${host_mouse}" default_mode REGEX "^#define DEFAULT_VIDEO_MODE[ \t]")
list(LENGTH default_mode mode_count)
if(NOT mode_count EQUAL 1)
  message(FATAL_ERROR "Missing or ambiguous default mouse video mode")
endif()
set(algorithms "${default_mode}\n")
foreach(name IN ITEMS TextScale LimitCoordinates EmulateCoordinates)
  ntvdm_function_body(body "${host_mouse}" "${name}")
  string(APPEND algorithms "${body}\n")
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/mouse-entry.h" CONTENT "${entry}" @ONLY)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/mouse-mode.h"
  CONTENT "#define MOUSE_DERIVED_MODE 1\n${mode}" @ONLY)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/original_mouse_ega_restore.h" CONTENT "${ega}" @ONLY)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/original_mouse_restore_dispatch.h"
  CONTENT "#undef jap_mouse\n${mode}\n${restore}" @ONLY)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/original_mouse_text_cursor.h"
  CONTENT "${show}\n${hide}" @ONLY)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/original_mouse_algorithms.h" CONTENT "${algorithms}" @ONLY)
mouse_io_body(route "GLOBAL void mouse_pointer_route_changed IFN1(int,active)")
ntvdm_function_body(relative_adapter "${host_mouse}" mvdm_softpc_mouse_apply)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/original_mouse_guest_algorithms.h"
  CONTENT "${algorithms}\n${route}\n${relative_adapter}" @ONLY)

fixture(relative-mouse-adapter CL test/mvdm-host/softpc.new/host/src/relative_mouse_adapter_test.c
  src/compat/mvdm_softpc_mouse_guest.c src/compat/mvdm_softpc_mouse_bridge.c
  src/compat/mvdm_softpc_mouse_input.c)
target_compile_options(relative-mouse-adapter_objects PRIVATE /std:c11 /WX /UNDEBUG)
target_compile_definitions(relative-mouse-adapter_objects PRIVATE
  WIN32 WINNT CCPU PROD ANSI V7VGA CPU_40_STYLE)
target_include_directories(relative-mouse-adapter_objects PRIVATE
  "${CMAKE_BINARY_DIR}" "${NTVDM_REPO}/src/compat/include"
  "${NTVDM_REPO}/src/compat/include/generated/x86/prod"
  "${NTVDM_REPO}/src/mvdm-host/softpc.new/base/inc"
  "${NTVDM_REPO}/src/mvdm-host/softpc.new/host/inc"
  "${NTVDM_REPO}/src/mvdm-host/softpc.new/base/ccpu386"
  "${NTVDM_REPO}/src/mvdm-host/inc")

set(mouse_targets)
foreach(kind IN ITEMS display_mode ega_restore restore_dispatch coordinates)
  set(target "original-mouse-${kind}")
  set(folder softpc.new/base/keymouse)
  if(kind STREQUAL "coordinates")
    set(folder softpc.new/host/src)
  elseif(kind STREQUAL "restore_dispatch")
    set(target original-mouse-cursor-state)
  endif()
  fixture(${target} CL "test/mvdm-host/${folder}/original_mouse_${kind}_test.c")
  set_property(TARGET ${target}_objects PROPERTY COMPILE_OPTIONS /nologo /TC /std:c11 /W3 /UNDEBUG)
  target_compile_definitions(${target}_objects PRIVATE CPU_40_STYLE)
  target_include_directories(${target}_objects PRIVATE "${CMAKE_BINARY_DIR}")
  list(APPEND mouse_targets "${target}")
endforeach()
add_custom_target(original-mouse-units DEPENDS ${mouse_targets} relative-mouse-adapter)
