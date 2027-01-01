# Independently authored Win95 diagnostics; never modify original guest images.
if(NOT NTVDM_ARCH STREQUAL "x86")
  return()
endif()
find_program(NTVDM_EDITBIN editbin REQUIRED)
set(win95_images)
foreach(kind IN ITEMS loader menu dos_restart bootlogo lfnapi jft pdb mouse_click)
  set(source "${NTVDM_REPO}/test/integration/observation/win95_${kind}_probe.c")
  set(entry entry)
  set(opt /O1)
  if(kind STREQUAL "lfnapi")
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
  if(kind STREQUAL "lfnapi")
    target_compile_options(win95_${kind}_object PRIVATE /W4 /WX)
    add_custom_target(win95-lfnapi DEPENDS "${output}/${image}.EXE")
  elseif(kind STREQUAL "jft")
    target_compile_options(win95_${kind}_object PRIVATE /W4 /WX)
    add_custom_target(win95-jft DEPENDS "${output}/${image}.EXE")
  elseif(kind STREQUAL "pdb")
    target_compile_options(win95_pdb_object PRIVATE /W4 /WX)
  endif()
  list(APPEND win95_images "${output}/${image}.EXE")
endforeach()
add_custom_target(win95-probes DEPENDS ${win95_images})

# Host-side test VDDs only; no product or release dependencies.
