# Owner-directed import of the proven SoftPC PCM stream; independent of NXVM frontend.
file(READ "${NTVDM_REPO}/src/lib-softpc/import.json" softpc_pcm_manifest)
string(JSON softpc_pcm_count LENGTH "${softpc_pcm_manifest}" files)
math(EXPR softpc_pcm_last "${softpc_pcm_count}-1")
set(softpc_pcm_objects)
foreach(index RANGE ${softpc_pcm_last})
  string(JSON path GET "${softpc_pcm_manifest}" files ${index} path)
  string(JSON expected GET "${softpc_pcm_manifest}" files ${index} sha256)
  file(SHA256 "${NTVDM_REPO}/src/lib-softpc/${path}" actual)
  if(NOT actual STREQUAL expected)
    message(FATAL_ERROR "SoftPC PCM source identity mismatch: ${path}")
  endif()
  string(JSON compile GET "${softpc_pcm_manifest}" files ${index} compile)
  if(compile)
    string(REGEX REPLACE "[.]c$" ".obj" object "obj/softpc-pcm/${path}")
    worker_unit("${object}" "${NTVDM_REPO}/src/lib-softpc/${path}"
      "/nologo /TC /c /MT /W4 /O2 /std:c11 /we4013 /I \"${NTVDM_REPO}/src/lib-softpc\"")
    list(APPEND softpc_pcm_objects "${object}")
  endif()
endforeach()
worker_archive("softpc-pcm.lib" ${softpc_pcm_objects})
add_custom_target(softpc-pcm-import DEPENDS "${CMAKE_BINARY_DIR}/softpc-pcm.lib")

worker_unit("obj/tests/softpc_pcm_stream.obj"
  "${NTVDM_REPO}/test/lib-softpc/lib/audio/pcm/stream_test.c"
  "/nologo /TC /c /MT /W4 /std:c11 /we4013 /I \"${NTVDM_REPO}/src/lib-softpc\"")
worker_link("softpc-pcm-stream-test.exe" "/nologo /out:$out"
  "kernel32.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/softpc_pcm_stream.obj" "softpc-pcm.lib")
worker_unit("obj/tests/softpc_sync_test.obj"
  "${NTVDM_REPO}/test/lib-softpc/lib/base/sync-test.c"
  "/nologo /TC /c /MT /W4 /WX /std:c11 /I \"${NTVDM_REPO}/src/lib-softpc\"")
worker_link("softpc-sync-test.exe" "/nologo /out:$out"
  "kernel32.lib libcmt.lib libvcruntime.lib libucrt.lib"
  INPUTS "obj/tests/softpc_sync_test.obj" "softpc-pcm.lib")

worker_unit("obj/compat/sb_pcm.obj" "${NTVDM_REPO}/src/compat/sb_pcm.c" "/nologo /TC /c /MT /W4 /O2 /I \"${NTVDM_REPO}/src\"")
worker_archive("softpc-sb-pcm.lib" "obj/compat/sb_pcm.obj")
