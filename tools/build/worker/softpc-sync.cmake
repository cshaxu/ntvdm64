# Exercise the shared Base sync implementation used by the frontend.
set(softpc_sync_objects)
foreach(path IN ITEMS lib-nxvm/lib/base/sync.c lib-nxvm/lib/base/win32/sync.c)
  string(REGEX REPLACE "[.]c$" ".obj" object "obj/softpc-sync/${path}")
  worker_unit("${object}" "${NTVDM_REPO}/src/${path}"
    "/nologo /TC /c /MT /W4 /O2 /std:c11 /we4013 /I \"${NTVDM_REPO}/src/lib-nxvm\" /I \"${nxvm_include}\"")
  list(APPEND softpc_sync_objects "${object}")
endforeach()
worker_archive("softpc-sync.lib" ${softpc_sync_objects})
worker_unit("obj/tests/softpc_sync_test.obj"
  "${NTVDM_REPO}/test/lib-nxvm/lib/base/sync-test.c"
  "/nologo /TC /c /MT /W4 /WX /std:c11 /I \"${NTVDM_REPO}/src/lib-nxvm\" /I \"${nxvm_include}\"")
worker_link("softpc-sync-test.exe" "/nologo /out:$out"
  "kernel32.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/softpc_sync_test.obj" "softpc-sync.lib")
