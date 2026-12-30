# Opt-in OEM/COMMAND tests share the current worker's compiler and RTL owners.
set(oem_test_dir "${CMAKE_BINARY_DIR}/oem-tests")
file(MAKE_DIRECTORY "${oem_test_dir}")
# OEM source/projection fixtures share the real filesystem provider objects.
# Archive extraction keeps unrelated fixtures free of unused provider code.
worker_archive("guest-filesystem-fixture-bindings.lib"
  "obj/compat/guest_fs.obj" "obj/compat/guest_oem.obj" "obj/compat/roots.obj"
  "obj/compat/guest_environment.obj" "obj/compat/host_context.obj"
  "obj/compat/guest_threads.obj" "obj/compat/guest_file_nt.obj" "obj/compat/rtl_status.obj")
function(oem_projection output source start end include_end)
  set(source "${NTVDM_REPO}/${source}")
  file(READ "${source}" text)
  string(REPLACE "\r\n" "\n" text "${text}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}")
  string(FIND "${text}" "${start}" begin)
  if(begin LESS 0)
    message(FATAL_ERROR "Missing OEM projection start: ${source}")
  endif()
  string(SUBSTRING "${text}" ${begin} -1 body)
  string(FIND "${body}" "${end}" length)
  if(length LESS 1)
    message(FATAL_ERROR "Missing OEM projection end: ${source}")
  endif()
  if(include_end)
    string(LENGTH "${end}" extra)
    math(EXPR length "${length}+${extra}")
  endif()
  string(SUBSTRING "${body}" 0 ${length} body)
  file(CONFIGURE OUTPUT "${oem_test_dir}/${output}" CONTENT "${body}" @ONLY)
  file(SHA256 "${source}" hash)
  file(CONFIGURE OUTPUT "${oem_test_dir}/${output}.sha256" CONTENT "${hash}\n" @ONLY)
endfunction()
oem_projection(dem-create-body.inc src/mvdm-host/dos/dem/demfile.c
  "VOID demCreateCommon (flCreateType)" "BOOL IsCdRomFile (PSTR pszPath)" FALSE)
oem_projection(dem-media-body.inc src/mvdm-host/dos/dem/demgset.c
  "BOOL\nGetMediaId(" "/* demGetDPB" FALSE)
oem_projection(dem-media-type.inc src/mvdm-host/dos/dem/dosdef.h
  "#pragma pack(1)\n\ntypedef struct _VOLINFO" "typedef VOLINFO *PVOLINFO;" TRUE)
oem_projection(cmd-temp-body.inc src/mvdm-host/dos/command/cmdredir.c
  "BOOL cmdCreateTempFile (phTempFile,ppszTempFile)" "\n}" TRUE)
oem_projection(cmd-directory-body.inc src/mvdm-host/dos/command/cmdmisc.c
  "VOID cmdGetCurrentDir (VOID)" "\n}" TRUE)
oem_projection(cmd-tail-body.inc src/mvdm-host/dos/command/cmdmisc.c
  "    pSrc = strrchr(VDMInfo.AppName" "    if (DosEnvCreated)" FALSE)

set(oem_test_profile "/nologo /TC /c /MT /W4 /DWIN32 /DWINNT /FI\"${NTVDM_REPO}/src/compat/xp-abi/nt.h\"")
foreach(path IN ITEMS src src/mvdm-host/inc src/mvdm-host/oemuni
    src/ntvdm-exe/softpc src/compat/include src/compat/xp-abi
    src/compat/xp-abi/abi)
  string(APPEND oem_test_profile " /I\"${NTVDM_REPO}/${path}\"")
endforeach()
string(APPEND oem_test_profile " /I\"${oem_test_dir}\"")
# File contracts exercise the real drive resolver with a private memory namespace.
worker_unit("obj/tests/oem/memory-fs.obj" "${NTVDM_REPO}/test/support/unit/mock_fs.c" "${oem_test_profile} /Gy /std:c11")
worker_unit("obj/tests/oem/memory-provider.obj" "${NTVDM_REPO}/src/compat/guest-fs/guest_fs.c"
  "${oem_test_profile} /Gy /std:c11 /FI\"${NTVDM_REPO}/test/support/unit/mock_fs.h\"")
set(oem_memory "obj/tests/oem/memory-fs.obj" "obj/tests/oem/memory-provider.obj")
function(oem_test name source profile)
  set(object "obj/tests/oem/${name}.obj")
  worker_unit("${object}" "${NTVDM_REPO}/${source}" "${profile}")
  worker_link("${name}.exe" "/nologo /out:$out /map:$out.map"
    "kernel32.lib pathcch.lib user32.lib gdi32.lib advapi32.lib ntdll.lib legacy_stdio_definitions.lib libcmt.lib libvcruntime.lib libucrt.lib"
    INPUTS "${object}" ${ARGN} "guest-filesystem-fixture-bindings.lib" "lib-thread.lib")
  set_property(GLOBAL APPEND PROPERTY oem_tests "${CMAKE_BINARY_DIR}/${name}.exe")
endfunction()
# PIF fixtures substitute the ANSI root queries. Keep the real wide entry
# points for OEM conversion without supplying a second ANSI implementation.
worker_unit("obj/tests/oem/pif-roots.obj" "${NTVDM_REPO}/src/compat/guest-fs/roots.c"
  "${binding_flags} /DNtvdmGetSystemDirectoryA=oem_real_system_a /DNtvdmGetWindowsDirectoryA=oem_real_windows_a")
foreach(kind IN ITEMS family failure)
  oem_test("oemuni-${kind}-fixture" "test/mvdm-host/oemuni/oemuni_${kind}_fixture.c"
    "${oem_test_profile}" "obj/oemuni/file.obj" "obj/oemuni/process.obj")
endforeach()
oem_test(oem-mapped-boundary-fixture test/integration/private-drives/oem-boundary.c
  "${oem_test_profile}" "obj/oemuni/file.obj" "obj/oemuni/process.obj")
oem_test(oemuni-dbcs-fixture test/mvdm-host/oemuni/oemuni_dbcs_fixture.c "${oem_test_profile}" ${oem_memory})
foreach(kind IN ITEMS expand_failure font)
  string(REPLACE "_" "-" name "${kind}")
  oem_test("oemuni-${name}-fixture" "test/mvdm-host/oemuni/oemuni_${kind}_fixture.c" "${oem_test_profile}")
endforeach()
oem_test(oemuni-font-retry-fixture test/mvdm-host/dos/dem/oemuni_font_retry_fixture.c "${oem_test_profile}")
oem_test(oemuni-media-fixture test/mvdm-host/dos/dem/oemuni_media_fixture.c "${oem_test_profile}")
oem_test(oem-support-fixture test/mvdm-host/oemuni/oem_support_fixture.c
  "${oem_test_profile}" "obj/oemuni/file.obj" "obj/oemuni/process.obj")
oem_test(cmd-temp-fixture test/mvdm-host/dos/command/temp_file_fixture.c "${oem_test_profile}")
oem_test(cmd-tail-fixture test/mvdm-host/dos/command/command_tail_fixture.c "${oem_test_profile}")
oem_test(cmd-svc-probe test/mvdm-host/dos/command/command_service_fixture.c
  "${oem_test_profile}" "obj/command/cmddisp.obj")
worker_group(command-dos-units "cmd-svc-probe.exe" "cmd-tail-fixture.exe" "cmd-temp-fixture.exe")
oem_test(oemuni-config-path-fixture test/compat/guest-fs/oemuni_config_path_fixture.c
  "${oem_test_profile}" "obj/compat/guest_fs.obj")
oem_test(oemuni-pif-fault-fixture test/mvdm-host/softpc-new/host/src/oemuni_pif_fault_fixture.c
  "${profile_1}" "obj/tests/oem/pif-roots.obj" "obj/oemuni/process.obj")
oem_test(oemuni-pif-root-fixture test/integration/fixtures/oemuni_pif_root_fixture.c
  "${profile_1}" "obj/ntvdm/session/session.obj" "obj/compat/lease.obj"
  "obj/compat/media.obj" "obj/compat/roots.obj" "obj/host/nt_pif.obj" "obj/oemuni/process.obj"
  "obj/compat/host_context.obj" "obj/compat/guest_fs.obj")
oem_test(oemuni-pif-parser-fixture test/mvdm-host/softpc-new/host/src/oemuni_pif_parser_fixture.c
  "${profile_1}" "obj/tests/oem/pif-roots.obj" "obj/oemuni/process.obj")
oem_test(oemuni-pif-caller-fixture test/mvdm-host/dos/command/oemuni_pif_caller_fixture.c
  "${profile_1} /I\"${NTVDM_REPO}/src/mvdm-host/dos/command\""
  "obj/command/cmdpif.obj" "obj/oemuni/file.obj" "obj/oemuni/process.obj" ${oem_memory})
# Original disk call paths with test-only native I/O traps (never host volumes).
oem_projection(raw-dem-dpm.inc src/mvdm-host/dos/dem/demioctl.c
  "if (!demGetDiskFreeSpace(Drive," "if (!DeviceIoControl(hVolume," FALSE)
oem_projection(raw-fixed-handles.inc src/mvdm-host/softpc.new/host/src/nt_fdisk.c
  "BOOL get_fdisk_handle(PFDISKDATA fdisk_data, USHORT pdb, BOOL auto_lock)" "void fdisk_heart_beat(void)" FALSE)
oem_projection(raw-fixed-io.inc src/mvdm-host/softpc.new/host/src/nt_fdisk.c
  "ULONG nt_fdisk_read(" "BOOL nt_fdisk_close(BYTE drive)" FALSE)
oem_projection(raw-floppy-handles.inc src/mvdm-host/softpc.new/host/src/nt_rflop.c
  "HANDLE get_drive_handle(UTINY drive, USHORT pdb, BOOL auto_lock)\n{" "VOID HostFloppyReset(VOID)" FALSE)
oem_projection(raw-floppy-io.inc src/mvdm-host/softpc.new/host/src/nt_rflop.c
  "ULONG nt_floppy_read(BYTE drive" "int DiskOpenRetry(char chDrive)" FALSE)
oem_test(raw-disk-boundary-fixture test/mvdm-host/softpc-new/host/src/raw_disk_boundary_test.c
  "${oem_test_profile}" ${oem_memory})
worker_group(oem-bounded-units
  "oemuni-dbcs-fixture.exe" "oemuni-expand-failure-fixture.exe"
  "oemuni-font-fixture.exe" "oemuni-font-retry-fixture.exe" "oemuni-media-fixture.exe"
  "oemuni-pif-fault-fixture.exe" "oemuni-pif-parser-fixture.exe" "oemuni-pif-caller-fixture.exe")
get_property(oem_tests GLOBAL PROPERTY oem_tests)
add_custom_target(oem-tests DEPENDS ${oem_tests})
