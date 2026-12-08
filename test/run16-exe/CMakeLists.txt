add_executable(run16-image-admission-test image_admission_test.c
  "${CMAKE_SOURCE_DIR}/src/run16-exe/image_classification.c")
target_include_directories(run16-image-admission-test PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_options(run16-image-admission-test PRIVATE /W4 /WX)
add_test(NAME run16-image-admission COMMAND run16-image-admission-test)
