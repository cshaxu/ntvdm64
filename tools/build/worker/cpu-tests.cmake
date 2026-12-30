# Selected original CCPU declaration/profile checks. Negative targets are
# explicit, expected compiler failures and are never part of product/all.
get_target_property(pic_profile unit_obj_tests_pic_reset_eoi_test_obj COMPILE_FLAGS)
worker_unit("obj/tests/slave_bios_eoi_test.obj"
  "${NTVDM_REPO}/test/integration/ccpu/slave_bios_eoi_test.c" "${pic_profile}")
get_target_property(pic_inputs image_pic_reset_eoi_test_exe WORKER_LINK_INPUTS)
list(REMOVE_ITEM pic_inputs "obj/tests/pic_reset_eoi_test.obj")
list(PREPEND pic_inputs "obj/tests/slave_bios_eoi_test.obj")
get_property(pic_prefix GLOBAL PROPERTY image_pic_reset_eoi_test_exe_prefix)
get_property(pic_suffix GLOBAL PROPERTY image_pic_reset_eoi_test_exe_suffix)
worker_link("slave-bios-eoi-test.exe" "${pic_prefix}" "${pic_suffix}" INPUTS ${pic_inputs})
worker_group(pic-bios-contracts "pic-reset-eoi-test.exe" "slave-bios-eoi-test.exe")
get_target_property(cpu_profile unit_obj_ccpu_c_neg64_obj COMPILE_FLAGS)
if(NOT cpu_profile MATCHES "/DCPU_40_STYLE" OR NOT cpu_profile MATCHES "/DSPC386"
   OR NOT cpu_profile MATCHES "/DANSI" OR cpu_profile MATCHES "/G[zr]")
  message(FATAL_ERROR "CPU contracts require the selected ANSI/cdecl CCPU profile")
endif()
# Current original NT/SDK headers expose anonymous unions and historical
# declaration/linkage warnings. Keep signature C4113 fatal, as the negative
# pointer tests require, while excluding only these known header diagnostics.
set(abi_checks "/WX /wd4005 /wd4201 /wd4273 /wd4028")
# Precompile only the forced NT header. Each rejection keeps its own
# definitions and compiles the original declarations and bad pointer live.
set(abi_header "${NTVDM_REPO}/src/compat/xp-abi/nt.h")
set(rejected_profile "${cpu_profile}")
if(NOT CMAKE_DISABLE_PRECOMPILE_HEADERS)
  string(REPLACE "/FI \"${abi_header}\"" "" rejected_profile "${cpu_profile}")
  if(rejected_profile MATCHES "/FI")
    set(rejected_profile "${cpu_profile}")
  endif()
endif()
foreach(pair IN ITEMS "ccpu-neg64|ccpu_neg64_test|CCPU_NEG64_WRONG_ABI"
    "ccpu-leaf|ccpu_leaf_declarations|CPU_LEAF_ABI_NEGATIVE")
  string(REPLACE "|" ";" parts "${pair}")
  list(GET parts 0 name)
  list(GET parts 1 source)
  list(GET parts 2 negative)
  worker_unit("obj/tests/${name}.obj" "${NTVDM_REPO}/test/mvdm-host/softpc-new/base/ccpu386/${source}.c"
    "${cpu_profile} /O2 ${abi_checks}")
  worker_unit("obj/tests/${name}-negative.obj" "${NTVDM_REPO}/test/mvdm-host/softpc-new/base/ccpu386/${source}.c"
    "${rejected_profile} /O2 ${abi_checks} /D${negative}=1")
  if(NOT rejected_profile STREQUAL cpu_profile)
    string(MAKE_C_IDENTIFIER "unit_obj/tests/${name}-negative.obj" unit)
    target_precompile_headers(${unit} PRIVATE "${abi_header}")
  endif()
  worker_group("${name}-negative" "obj/tests/${name}-negative.obj")
endforeach()
worker_link("ccpu-neg64.exe" "/nologo /machine:x86 /subsystem:console /out:$out /map:$out.map"
  "kernel32.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/ccpu-neg64.obj" "obj/ccpu/c_neg64.obj")
worker_group(ccpu-neg64 "ccpu-neg64.exe")
worker_group(ccpu-leaf "obj/tests/ccpu-leaf.obj")

set(notification_source "${NTVDM_REPO}/src/mvdm-host/softpc.new/base/ccpu386/c_main.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${notification_source}")
file(READ "${notification_source}" body)
string(REPLACE "\r\n" "\n" body "${body}")
string(REGEX MATCH "LOCAL volatile IUM32[ \t]+cpu_interrupt_map = 0;" projection "${body}")
string(APPEND projection "\n")
foreach(name IN ITEMS CPU_HW_INT_MASK CPU_SIGIO_EXCEPTION_MASK CPU_SAD_EXCEPTION_MASK
    CPU_RESET_EXCEPTION_MASK CPU_SIGALRM_EXCEPTION_MASK)
  string(REGEX MATCH "#define[ \t]+${name}[ \t]+\\(1 << [0-9]+\\)[ \t]*" part "${body}")
  if(NOT part)
    message(FATAL_ERROR "Missing notification mask: ${name}")
  endif()
  string(APPEND projection "${part}\n")
endforeach()
foreach(name IN ITEMS clear_any_thingies c_cpu_raise_event c_cpu_take_event)
  string(REGEX MATCH "(LOCAL|GLOBAL) (VOID|IUM32|IBOOL) ${name} IFN[01]\\([^\n]*\\)\n\\{" start "${body}")
  if(NOT start)
    message(FATAL_ERROR "Missing notification function: ${name}")
  endif()
  string(FIND "${body}" "${start}" begin)
  string(FIND "${body}" "${start}" last REVERSE)
  if(NOT begin EQUAL last)
    message(FATAL_ERROR "Ambiguous notification function: ${name}")
  endif()
  string(SUBSTRING "${body}" ${begin} -1 tail)
  string(FIND "${tail}" "\n}" end)
  if(end LESS 0)
    message(FATAL_ERROR "Missing notification function end: ${name}")
  endif()
  math(EXPR end "${end}+2")
  string(SUBSTRING "${tail}" 0 ${end} part)
  string(APPEND projection "${part}\n")
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/notification_body.inc" CONTENT "${projection}" @ONLY)
worker_unit("obj/tests/ccpu-notification.obj"
  "${NTVDM_REPO}/test/mvdm-host/softpc-new/base/ccpu386/ccpu_notification_fixture.c"
  "/nologo /W4 /MT /TC /I\"${CMAKE_BINARY_DIR}\"" "notification_body.inc")
worker_link("ccpu-notification.exe" "/nologo /out:$out" "kernel32.lib synchronization.lib"
  INPUTS "obj/tests/ccpu-notification.obj")
worker_group(ccpu-notification "ccpu-notification.exe")
include("${CMAKE_CURRENT_LIST_DIR}/../SourceProjection.cmake")
ntvdm_source_projection(npx-dispatch.inc
  "${NTVDM_REPO}/src/mvdm-host/softpc.new/base/ccpu386/zfrsrvd.c"
  "GLOBAL IBOOL NpxIntrNeeded = FALSE;" "" "" TRUE)
foreach(profile IN ITEMS 386 486)
  set(npx_flags "/nologo /TC /MT /W4 /I\"${CMAKE_BINARY_DIR}\"")
  if(profile STREQUAL "486")
    string(APPEND npx_flags " /DSPC486")
  endif()
  worker_unit("obj/tests/ccpu-npx-${profile}.obj"
    "${NTVDM_REPO}/test/mvdm-host/softpc-new/base/ccpu386/ccpu_npx_dispatch_test.c"
    "${npx_flags}" "npx-dispatch.inc")
  worker_link("ccpu-npx-${profile}.exe" "/nologo /out:$out" "kernel32.lib"
    INPUTS "obj/tests/ccpu-npx-${profile}.obj")
endforeach()
worker_group(ccpu-npx-dispatch "ccpu-npx-386.exe" "ccpu-npx-486.exe")
worker_group(ccpu-stack-transition "ccpu-stack-transition-test.exe")
ntvdm_source_projection(event-halt.inc "${notification_source}"
  "       while ( TRUE )" "\tquick_mode = FALSE;\n\n#endif\t/* PIG */" "" FALSE)
ntvdm_source_projection(event-reset.inc "${notification_source}"
  "   /* Action RESET first." "   /* Action Insignia" "" FALSE)
ntvdm_source_projection(event-timer.inc "${notification_source}"
  "   /* Action Insignia" "   /* INTEL inter instruction" "" FALSE)
ntvdm_source_projection(event-irq.inc "${notification_source}"
  "   if (GET_IF() && c_cpu_take_event(CPU_HW_INT_MASK))" "#else\t/* SFELLOW */" "" FALSE)
ntvdm_source_projection(event-quick-arm.inc "${notification_source}"
  "   /* Determine if we can go into quick mode */"
  "   goto DO_INST;\n   }\n\n#define MAP_BASE_ADDR" "" FALSE)
ntvdm_source_projection(event-producer.inc "${notification_source}"
  "   GLOBAL VOID\n   c_cpu_interrupt IFN2"
  "   GLOBAL VOID\n   c_cpu_reset IFN0()" "" FALSE)
ntvdm_source_projection(event-quick-tick.inc "${notification_source}"
  "#define QUICK_EVENT_TICK()" "\n#endif /* SYNCH_TIMERS */\n#else\t/* SFELLOW */" "" FALSE)
ntvdm_source_projection(event-calibration.inc "${notification_source}"
  "LOCAL IU32 cpu_calibration_count;" "GLOBAL IUH PigSynchCount" "" FALSE)
worker_unit("obj/tests/ccpu-event-consumers.obj"
  "${NTVDM_REPO}/test/mvdm-host/softpc-new/base/ccpu386/ccpu_event_consumers.c"
  "/nologo /TC /MT /W3 /DPROD /I\"${CMAKE_BINARY_DIR}\""
  "notification_body.inc" "event-halt.inc" "event-reset.inc" "event-timer.inc" "event-irq.inc" "event-quick-arm.inc" "event-producer.inc" "event-quick-tick.inc" "event-calibration.inc")
worker_link("ccpu-event-consumers.exe" "/nologo /out:$out" "kernel32.lib"
  INPUTS "obj/tests/ccpu-event-consumers.obj")
worker_group(ccpu-event-consumers "ccpu-event-consumers.exe")
get_target_property(tlb_profile unit_obj_ccpu_c_tlb_obj COMPILE_FLAGS)
worker_unit("obj/tests/ccpu-tlb-test.obj"
  "${NTVDM_REPO}/test/mvdm-host/softpc-new/base/ccpu386/ccpu_tlb_test.c" "${tlb_profile}")
set(tlb_units "obj/tests/ccpu-tlb-test.obj" "obj/ccpu/c_tlb.obj")
if(SPC486)
  list(APPEND tlb_units "obj/ccpu/invlpg.obj")
endif()
worker_link("ccpu-tlb-test.exe" "/nologo /opt:ref /out:$out /map:$out.map" "kernel32.lib"
  INPUTS ${tlb_units})
worker_group(ccpu-tlb-test "ccpu-tlb-test.exe")
if(SPC486)
  # Run the selected original CCPU in-process with the bounded CPU fixture inputs.
  get_target_property(spc486_inputs image_ccpu_throughput_fixture_exe WORKER_LINK_INPUTS)
  list(REMOVE_ITEM spc486_inputs "obj/tests/ccpu_throughput_fixture.obj")
  get_property(spc486_prefix GLOBAL PROPERTY image_ccpu_throughput_fixture_exe_prefix)
  get_property(spc486_suffix GLOBAL PROPERTY image_ccpu_throughput_fixture_exe_suffix)
  worker_unit("obj/tests/ccpu-spc486.obj"
    "${NTVDM_REPO}/test/mvdm-host/softpc-new/base/ccpu386/ccpu_spc486_test.c" "${cpu_profile}")
  worker_link("ccpu-spc486.exe" "${spc486_prefix}" "${spc486_suffix}"
    INPUTS "obj/tests/ccpu-spc486.obj" ${spc486_inputs})
  worker_group(ccpu-spc486 "ccpu-spc486.exe")
endif()
worker_unit("obj/tests/native-int-prefix.obj"
  "${NTVDM_REPO}/test/integration/observation/native_int_prefix_control.c" "/nologo /W3 /MT /O2")
worker_link("native-int-prefix.exe" "/nologo /out:$out" "kernel32.lib"
  INPUTS "obj/tests/native-int-prefix.obj")
worker_group(native-int-prefix "native-int-prefix.exe")
worker_group(cpu-contracts "ccpu-neg64.exe" "obj/tests/ccpu-leaf.obj"
  "ccpu-notification.exe" "native-int-prefix.exe")

worker_unit("obj/tests/ccpu-dma-transfer.obj"
  "${NTVDM_REPO}/test/integration/ccpu/dma_transfer_fixture.c" "${profile_1}")
worker_link("ccpu-dma-transfer.exe" "/nologo /force:multiple /out:$out /map:$out.map"
  "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib ole32.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/ccpu-dma-transfer.obj" ${ccpu_memory_inputs})
worker_group(ccpu-dma-transfer "ccpu-dma-transfer.exe")

# Reuse original CPU setup, but keep ROM acceptance separate from the optional
# extended-memory fixture; neither result substitutes for the other.
worker_unit("obj/tests/ccpu-option-rom.obj"
  "${NTVDM_REPO}/test/integration/ccpu/ccpu_bounded_execution_fixture.c"
  "${profile_1} /DCCPU_OPTION_ROM")
worker_link("ccpu-option-rom.exe" "/nologo /force:multiple /out:$out /map:$out.map"
  "kernel32.lib user32.lib gdi32.lib advapi32.lib ntdll.lib rpcrt4.lib ole32.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/ccpu-option-rom.obj" ${ccpu_memory_inputs})
worker_group(ccpu-option-rom "ccpu-option-rom.exe")
