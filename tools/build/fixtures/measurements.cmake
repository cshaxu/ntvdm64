fixture(window-render LINKDEFAULT src/lib-nxvm/lib/kvm-window/render.c
  test/integration/observation/measure-window-render.c)
set_property(TARGET window-render_objects PROPERTY COMPILE_OPTIONS
  /nologo /TC /W4 /WX /O2 /std:c11 /D_CRT_SECURE_NO_WARNINGS)
target_include_directories(window-render_objects PRIVATE
  "${NTVDM_REPO}/src/ntcon-exe" "${NTVDM_REPO}/src/lib-nxvm")
fixture_objects(worker_measure src/compat/mvdm_softpc_mouse_input.c
  test/integration/observation/measure-worker-primitives.c)
set_property(TARGET worker_measure_objects PROPERTY COMPILE_OPTIONS /nologo /TC /W4 /WX /O2)
foreach(kind IN ITEMS worker-primitives worker-primitives-high-resolution)
  set(publisher src/compat/publication.c)
  if(kind STREQUAL "worker-primitives-high-resolution")
    set(publisher test/integration/observation/publication_high_resolution_measured.c)
  endif()
  fixture(${kind} LINK ${publisher} @worker_measure)
  set_property(TARGET ${kind}_objects PROPERTY COMPILE_OPTIONS /nologo /TC /W4 /WX /O2)
endforeach()
