include_guard(GLOBAL)
include("${CMAKE_CURRENT_LIST_DIR}/VerifySharedImport.cmake")

# The worker graph normally chooses the CRT per object.
block()
  set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
  if(NTVDM_LIB)
    set(CMAKE_AR "${NTVDM_LIB}")
  endif()
  set(BUILD_SHARED_LIBS OFF)
  set(LIB_CONSOLE_ONLY OFF)
  add_subdirectory("${NTVDM_REPO}/src/lib" shared/lib EXCLUDE_FROM_ALL)
  add_subdirectory("${NTVDM_REPO}/src/kvm" shared/kvm EXCLUDE_FROM_ALL)
  foreach(target lib-base lib-base-core lib-window lib-console lib-console-broker kvm-base kvm-console kvm-session kvm-window)
    target_compile_options(${target} PRIVATE /O2 /Gy /we4013)
  endforeach()
endblock()

# Both product linkers invoke link.exe directly. Supply both the archive
# locations and their file dependencies for each custom image.
function(shared_frontend_link image)
  # The session is compiled into NTCON and included directly by contract fixtures.
  set(consumers ntcon.exe frontend-console-wire-observer.exe native-vt-fidelity.exe
    frontend-window-library-test.exe frontend-window-controller-test.exe
    frontend-window-keyboard-test.exe frontend-window-mouse-test.exe
    console-frontend-test.exe console-video-test.exe console-pointer-contract-test.exe
    frontend-text-handoff-test.exe console-channel-lifetime-test.exe
    console-frame-failure-test.exe frontend-frame-codepage-test.exe console-client-test.exe)
  if(image IN_LIST consumers)
    set(archives kvm-session kvm-window kvm-console kvm-base lib-console-broker lib-console lib-window lib-base-core)
    list(APPEND inputs user32.lib gdi32.lib imm32.lib bcrypt.lib)
  elseif(image MATCHES "^(monitor-rpc-test|monitor-session-test|base-client-rpc-first-test|native-gui-startup-probe)[.]exe$")
    set(archives lib-base lib-base-core)
  else()
    return()
  endif()
  foreach(target IN LISTS archives)
    list(APPEND inputs "$<TARGET_FILE:${target}>")
    list(APPEND dependencies ${target})
  endforeach()
  set(inputs "${inputs}" PARENT_SCOPE)
  set(dependencies "${dependencies}" PARENT_SCOPE)
endfunction()
