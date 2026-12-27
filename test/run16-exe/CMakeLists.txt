add_executable(run16-image-admission-test image_admission_test.c
  "${CMAKE_SOURCE_DIR}/src/run16-exe/admission.c")
target_include_directories(run16-image-admission-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(run16-image-admission-test PRIVATE /W4 /WX /Gy)
target_link_options(run16-image-admission-test PRIVATE /OPT:REF)
add_test(NAME run16-exe.image.admission COMMAND run16-image-admission-test)
