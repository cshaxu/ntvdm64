# Shared Base sync and PCM use the same checked import as the frontend.
set(softpc_pcm_objects)
foreach(path IN LISTS nxvm_pcm_sources)
  string(REGEX REPLACE "[.]c$" ".obj" object "obj/softpc-pcm/${path}")
  worker_unit("${object}" "${NTVDM_REPO}/src/${path}"
    "/nologo /TC /c /MT /W4 /O2 /std:c11 /we4013 /I \"${NTVDM_REPO}/src/lib-nxvm\"")
  list(APPEND softpc_pcm_objects "${object}")
endforeach()
worker_archive("softpc-pcm.lib" ${softpc_pcm_objects})
add_custom_target(softpc-pcm-import DEPENDS "${CMAKE_BINARY_DIR}/softpc-pcm.lib")

worker_unit("obj/tests/softpc_pcm_stream.obj"
  "${NTVDM_REPO}/test/lib-nxvm/lib/audio/pcm/stream_test.c"
  "/nologo /TC /c /MT /W4 /std:c11 /we4013 /I \"${NTVDM_REPO}/src/lib-nxvm\"")
worker_link("softpc-pcm-stream-test.exe" "/nologo /out:$out"
  "kernel32.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/softpc_pcm_stream.obj" "softpc-pcm.lib")
worker_unit("obj/tests/softpc_sync_test.obj"
  "${NTVDM_REPO}/test/lib-nxvm/lib/base/sync-test.c"
  "/nologo /TC /c /MT /W4 /WX /std:c11 /I \"${NTVDM_REPO}/src/lib-nxvm\"")
worker_link("softpc-sync-test.exe" "/nologo /out:$out"
  "kernel32.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/softpc_sync_test.obj" "softpc-pcm.lib")

worker_unit("obj/compat/sb_pcm.obj" "${NTVDM_REPO}/src/compat/sb_pcm.c" "/nologo /TC /c /MT /W4 /O2 /I \"${NTVDM_REPO}/src\"")
worker_archive("softpc-sb-pcm.lib" "obj/compat/sb_pcm.obj")
