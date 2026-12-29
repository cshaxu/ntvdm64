# Eight current-object contracts share fixture production, not runtime state.
set(contract_common "/nologo /TC /c /W4 /MT /Od /D_CRT_SECURE_NO_WARNINGS")
set(contract_headers "/DNTVDM /DSPC386 /DANSI /I\"${NTVDM_REPO}/src/mvdm-host/softpc.new/host/inc\" /I\"${NTVDM_REPO}/src/mvdm-host/softpc.new/base/inc\"")
function(softpc_contract name directory negative size flags libraries)
  set(source "${NTVDM_REPO}/test/mvdm-host/${directory}/${name}_object_contract_fixture.c")
  set(object "obj/tests/object-contract/${name}.obj")
  worker_unit("${object}" "${source}" "${contract_common} ${flags}")
  worker_link("${name}-object-contract.exe" "/nologo /out:$out /map:$out.map"
    "kernel32.lib ${libraries}" INPUTS "${object}" ${ARGN})
  worker_group("softpc-${name}" "${name}-object-contract.exe")
  set(rejected "obj/tests/object-contract/${name}-negative.obj")
  worker_unit("${rejected}" "${source}"
    "${contract_common} ${flags} /D${negative}=${size}")
  # Preserve the fixture's own Windows prefix, including its lean/full choice.
  # Only the guarded SDK include is reusable. Compile the rejection every time.
  if(NOT CMAKE_DISABLE_PRECOMPILE_HEADERS)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}")
    file(READ "${source}" prefix LIMIT 1024)
    if(prefix MATCHES "^/[*]([^*]|[*][^/])*[*]/[ \t\r\n]+((#define WIN32_LEAN_AND_MEAN[\r\n]+)?#include <windows[.]h>[\r\n]+)")
      set(header "${CMAKE_CURRENT_BINARY_DIR}/obj/tests/object-contract/${name}-negative.h")
      file(GENERATE OUTPUT "${header}" CONTENT "${CMAKE_MATCH_2}")
      string(MAKE_C_IDENTIFIER "unit_${rejected}" unit)
      get_target_property(owner ${unit} ALIASED_TARGET)
      if(owner)
        set(unit "${owner}")
      endif()
      target_precompile_headers(${unit} PRIVATE "${header}")
    endif()
  endif()
  worker_group("softpc-${name}-negative" "${rejected}")
  set_property(GLOBAL APPEND PROPERTY softpc_contracts "${CMAKE_BINARY_DIR}/${name}-object-contract.exe")
endfunction()
softpc_contract(qevnt softpc-new/base/system MVDM_QEV_EXPECT_HANDLE_BYTES 4
  "/I\"${NTVDM_REPO}/src\"" "" obj/system/qevnt.obj)
softpc_contract(ios softpc-new/base/support MVDM_IO_EXPECT_WORD_BYTES 4
  "${contract_headers} /I\"${NTVDM_REPO}/src\"" ""
  obj/support/ios.obj obj/ccpu/in.obj obj/ccpu/out.obj)
softpc_contract(gfi softpc-new/base/disks MVDM_GFI_EXPECT_TABLE_BYTES 4 "${contract_headers} /DPROD" ""
  obj/disks/gfi.obj obj/disks/gfi_mpty.obj)
softpc_contract(keycode softpc-new/host/src MVDM_KEYCODE_EXPECT_EVENT_BYTES 4 "${contract_headers}" "user32.lib ntdll.lib"
  obj/host/nt_keycd.obj obj/host/nt_input.obj)
softpc_contract(nls softpc-new/host/src MVDM_NLS_EXPECT_CAPACITY 4
  "/I\"${NTVDM_REPO}/src/mvdm-host/softpc.new/host/inc\"" "user32.lib"
  obj/host/nt_nls.obj obj/host/softpc-resource.res)
softpc_contract(umb softpc-new/host/src MVDM_UMB_EXPECT_NODE_BYTES 4
  "${contract_headers} /DCPU_40_STYLE /DCCPU /DV7VGA /DPROD" "" obj/host/nt_umb.obj)
softpc_contract(vdd softpc-new/host/src MVDM_VDD_EXPECT_HANDLER_BYTES 4
  "${contract_headers} /DPROD" ""
  obj/host/nt_vdd.obj obj/support/ios.obj obj/ccpu/in.obj obj/ccpu/out.obj)
softpc_contract(niddb softpc-new/base/bios MVDM_NIDDB_EXPECT_POINTER_BYTES 8 "" "" obj/bios/virtual.obj)
worker_group(softpc-provider-units "gfi-object-contract.exe" "ios-object-contract.exe"
  "keycode-object-contract.exe" "niddb-object-contract.exe" "nls-object-contract.exe"
  "qevnt-object-contract.exe" "umb-object-contract.exe" "vdd-object-contract.exe")
worker_cpu_dependency("niddb-intercept.obj" "obj/bios/virtual.obj")
add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/niddb-intercept.obj"
  COMMAND objcopy --redefine-sym _malloc=_niddb_test_malloc
    --redefine-sym _calloc=_niddb_test_calloc --redefine-sym _free=_niddb_test_free
    obj/bios/virtual.obj niddb-intercept.obj
  DEPENDS "${CMAKE_BINARY_DIR}/obj/bios/virtual.obj" VERBATIM)
worker_unit("obj/tests/niddb-no-retry.obj"
  "${NTVDM_REPO}/test/mvdm-host/softpc-new/base/bios/niddb_no_retry_fixture.c"
  "/nologo /TC /MT /Od")
worker_link("niddb-no-retry.exe" "/nologo /out:$out /map:$out.map" "kernel32.lib"
  INPUTS "obj/tests/niddb-no-retry.obj" "niddb-intercept.obj")
worker_group(niddb-no-retry "niddb-no-retry.exe")
get_property(softpc_contracts GLOBAL PROPERTY softpc_contracts)
add_custom_target(softpc-contracts DEPENDS ${softpc_contracts})

# Verify the single service record at the production RAP boundary.
worker_unit("obj/tests/netlib-packstr.obj" "${NTVDM_REPO}/test/non-mvdm/ds/netapi/netlib/packstr.c" "${profile_32}")
worker_link("netlib-packstr.exe" "/nologo /opt:ref /out:$out" "netapi32.lib kernel32.lib ntdll.lib legacy_stdio_definitions.lib"
  INPUTS "obj/tests/netlib-packstr.obj" "obj/compat/redirector_local.obj")
worker_group(netlib-packstr "netlib-packstr.exe")

# Preserve both rejected kernel-i386 boundaries and their original diagnostics.
set(modesw_source "${NTVDM_REPO}/src/mvdm-host/dpmi32/modesw.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${modesw_source}")
file(READ "${modesw_source}" modesw_text)
string(REPLACE "\r\n" "\n" modesw_text "${modesw_text}")
set(modesw_index 0)
foreach(modesw_if IN ITEMS 103 165)
  string(FIND "${modesw_text}" "#if !defined(_X86_) || defined(CCPU)" begin)
  if(begin LESS 0)
    message(FATAL_ERROR "Missing original modesw software-first branch")
  endif()
  string(SUBSTRING "${modesw_text}" ${begin} -1 tail)
  string(FIND "${tail}" "#endif" end)
  if(end LESS 0)
    message(FATAL_ERROR "Unterminated original modesw software-first branch")
  endif()
  math(EXPR length "${end}+6")
  string(SUBSTRING "${tail}" 0 ${length} guard)
  string(FIND "${guard}" "#error DIVERGENCE MVDM-HOST-DIV-619" rejection)
  if(rejection LESS 0)
    message(FATAL_ERROR "Missing kernel-i386 rejection")
  endif()
  string(SUBSTRING "${tail}" ${length} -1 modesw_text)
  string(PREPEND guard "#line ${modesw_if}\n")
  math(EXPR modesw_index "${modesw_index}+1")
  set(input "${CMAKE_BINARY_DIR}/generated/modesw-guard-${modesw_index}.c")
  file(GENERATE OUTPUT "${input}" CONTENT "${guard}\n")
  add_custom_target(modesw-guard-${modesw_index}
    COMMAND "${CMAKE_C_COMPILER}" /nologo /TC /E /D_X86_ /DCCPU "${input}" VERBATIM)
  add_custom_target(modesw-guard-${modesw_index}-negative
    COMMAND "${CMAKE_C_COMPILER}" /nologo /TC /E /D_X86_ "${input}" VERBATIM)
endforeach()
