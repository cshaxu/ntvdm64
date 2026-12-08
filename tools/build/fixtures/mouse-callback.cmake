# Current callback implementation, retaining independent nested guest frames.
if(NTVDM_ARCH STREQUAL "x86")
  set(mouse "${NTVDM_REPO}/src/mvdm-host/softpc.new/base/keymouse/mouse_io.c")
  ntvdm_source_projection(mouse-callback-return.inc "${mouse}"
    "LOCAL void mouse_callback_push IFN1(word, value)"
    "LOCAL void do_mouse_function IFN4(word *,m1,word *,m2,word *,m3,word *,m4)"
    "" TRUE)
  ntvdm_source_projection(mouse-callback-enter.inc "${mouse}"
    "LOCAL void jump_to_user_subroutine IFN3(MOUSE_CALL_MASK,condition_mask,word,segment,word,offset)"
    "" "" TRUE)
  set(hostmouse "${NTVDM_REPO}/src/mvdm-host/softpc.new/host/src/nt_mouse.c")
  set(consume "")
  foreach(name IN ITEMS host_os_mouse_pointer SuspendMouseInterrupts ResumeMouseInterrupts)
    ntvdm_function_body(body "${hostmouse}" "${name}")
    string(APPEND consume "${body}\n")
  endforeach()
  file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/mouse-consume.inc" CONTENT "${consume}" @ONLY)
  fixture(mouse-callback-reentry CL test/mvdm-host/softpc.new/base/keymouse/mouse_callback_reentry.c
    test/mvdm-host/softpc.new/host/src/mouse_consume_reentry.c)
  target_include_directories(mouse-callback-reentry_objects PRIVATE "${CMAKE_BINARY_DIR}")
endif()
