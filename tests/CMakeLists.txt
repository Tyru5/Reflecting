add_executable(check_png check_png.cpp)
target_compile_features(check_png PRIVATE cxx_std_20)
target_link_libraries(check_png PRIVATE PNG::PNG)

foreach(test_case IN ITEMS reflections mixed_scene invalid_input)
  add_test(NAME "${test_case}"
    COMMAND "${CMAKE_COMMAND}"
      "-DCASE=${test_case}"
      "-DRAYTRACER=$<TARGET_FILE:raytracer>"
      "-DCHECK_PNG=$<TARGET_FILE:check_png>"
      "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/${test_case}"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/cli.cmake"
  )
endforeach()
