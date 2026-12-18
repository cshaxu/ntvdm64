# Independently authored Win95 diagnostics; never modify original guest images.
if(NOT NTVDM_ARCH STREQUAL "x86")
  return()
endif()
find_program(NTVDM_EDITBIN editbin REQUIRED)
set(lfnpath_source "${NTVDM_REPO}/test/addon/win9x-drv/w9xlfn/386/lfn-path-win16.asm")
set(lfnpath_dir "${CMAKE_BINARY_DIR}/win95-lfnpath")
file(MAKE_DIRECTORY "${lfnpath_dir}")
add_custom_command(OUTPUT "${lfnpath_dir}/LFNPATH.EXE" "${lfnpath_dir}/LFNDEEP.EXE"
  COMMAND "${NTVDM_NASM}" -f bin -DLONG_CDS=1 -o "${lfnpath_dir}/LFNDEEP.EXE" "${lfnpath_source}"
  COMMAND "${NTVDM_NASM}" -f bin -o "${lfnpath_dir}/LFNPATH.EXE" "${lfnpath_source}"
  DEPENDS "${lfnpath_source}" "${NTVDM_NASM}" VERBATIM)
add_custom_target(win95-lfnpath DEPENDS "${lfnpath_dir}/LFNPATH.EXE" "${lfnpath_dir}/LFNDEEP.EXE")

set(win95_images)
foreach(kind IN ITEMS loader menu dos_restart bootlogo lfncmp95 lfnapi jft pdb mouse_click)
  set(source "${NTVDM_REPO}/test/integration/observation/win95_${kind}_probe.c")
  set(entry entry)
  set(opt /O1)
  if(kind STREQUAL "lfncmp95")
    set(image LFNTEST)
    set(source "${NTVDM_REPO}/test/integration/lfncmp95/win32-files.c")
    set(entry mainCRTStartup)
    set(opt /Od)
  elseif(kind STREQUAL "lfnapi")
    set(image LFNAPI)
    set(source "${NTVDM_REPO}/test/integration/lfncmp95/win9x-api.c")
  elseif(kind STREQUAL "jft")
    set(image JFTLIFE)
    set(source "${NTVDM_REPO}/test/integration/lfncmp95/jft-lifecycle.c")
  elseif(kind STREQUAL "pdb")
    set(image BOXTEST)
  elseif(kind STREQUAL "mouse_click")
    set(image MCLICK)
  elseif(kind STREQUAL "dos_restart")
    set(image DOSRET)
  elseif(kind STREQUAL "bootlogo")
    set(image DSP95)
  else()
    set(image MENU95)
  endif()
  set(output "${CMAKE_BINARY_DIR}/win95-${kind}")
  file(MAKE_DIRECTORY "${output}")
  add_library(win95_${kind}_object OBJECT EXCLUDE_FROM_ALL
    "${source}")
  target_compile_options(win95_${kind}_object PRIVATE
    /nologo /TC ${opt} /Oi /GS- /Zl /arch:IA32)
  target_compile_definitions(win95_${kind}_object PRIVATE
    _WIN32_WINNT=0x0400 WINVER=0x0400)
  add_custom_command(OUTPUT "${output}/${image}.EXE"
    COMMAND "${CMAKE_LINKER}" /nologo /nodefaultlib /entry:${entry}
      /subsystem:windows /osversion:4.0 /machine:x86 /dynamicbase:no
      /nxcompat:no /safeseh:no /stack:0x100000,0x1000
      "/out:${output}/${image}.EXE" "/map:${output}/${image}.MAP"
      $<TARGET_OBJECTS:win95_${kind}_object>
      kernel32.lib user32.lib advapi32.lib shell32.lib ole32.lib uuid.lib
    COMMAND "${NTVDM_EDITBIN}" /nologo /subsystem:windows,4.0 "${output}/${image}.EXE"
    DEPENDS win95_${kind}_object $<TARGET_OBJECTS:win95_${kind}_object>
      "${NTVDM_EDITBIN}"
    BYPRODUCTS "${output}/${image}.MAP" COMMAND_EXPAND_LISTS VERBATIM)
  if(kind STREQUAL "lfncmp95")
    target_compile_options(win95_${kind}_object PRIVATE /W4 /WX)
    add_custom_target(win95-lfncmp95 DEPENDS "${output}/${image}.EXE")
  elseif(kind STREQUAL "lfnapi")
    target_compile_options(win95_${kind}_object PRIVATE /W4 /WX)
    add_custom_target(win95-lfnapi DEPENDS "${output}/${image}.EXE")
  elseif(kind STREQUAL "jft")
    target_compile_options(win95_${kind}_object PRIVATE /W4 /WX)
    add_custom_target(win95-jft DEPENDS "${output}/${image}.EXE")
  elseif(kind STREQUAL "pdb")
    target_compile_options(win95_pdb_object PRIVATE /W4 /WX)
    guest_probe(win95-pdb PDBA.COM pdbcmp95_dos_probe.asm
      -DPDB_PAIR=1 -DPDB_YIELDS=8 -DROLE=65 -DPEER=66)
    guest_probe(win95-pdb PDBB.COM pdbcmp95_dos_probe.asm
      -DPDB_PAIR=1 -DPDB_YIELDS=8 -DROLE=66 -DPEER=65)
    get_property(pair GLOBAL PROPERTY guest_win95-pdb)
    list(APPEND win95_images ${pair})
  endif()
  list(APPEND win95_images "${output}/${image}.EXE")
endforeach()
add_custom_target(win95-probes DEPENDS ${win95_images})

# Host-side test VDDs only; no product or release dependencies.
set(lfn_unavailable_images)
foreach(kind IN ITEMS missing-init init-failed)
  set(target lfn-vdd-${kind})
  set(output "${CMAKE_BINARY_DIR}/${target}/W9XLFN.DLL")
  add_library(${target}-object OBJECT EXCLUDE_FROM_ALL
    "${NTVDM_REPO}/test/integration/lfncmp95/vdd-unavailable.c")
  target_compile_options(${target}-object PRIVATE /TC /O1 /Oi /GS- /Zl /W4 /WX /wd4191)
  set(exports /EXPORT:LfnDispatch=_LfnDispatch@0)
  if(kind STREQUAL "missing-init")
    target_compile_definitions(${target}-object PRIVATE LFN_TEST_MISSING_INIT)
  else()
    list(APPEND exports /EXPORT:LfnInit=_LfnInit@0)
  endif()
  file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/${target}")
  add_custom_command(OUTPUT "${output}"
    COMMAND "${CMAKE_LINKER}" /nologo /dll /noentry /nodefaultlib /machine:x86
      "/out:${output}" ${exports} $<TARGET_OBJECTS:${target}-object> kernel32.lib
    DEPENDS ${target}-object $<TARGET_OBJECTS:${target}-object>
    COMMAND_EXPAND_LISTS VERBATIM)
  list(APPEND lfn_unavailable_images "${output}")
endforeach()
add_custom_target(lfn-vdd-unavailable DEPENDS ${lfn_unavailable_images})
