include(GoogleTest)

add_executable(dsl_tests
  version_test.cpp
  check_test.cpp
  interpreter_test.cpp
  property_test.cpp
  examples_test.cpp
  build/flags_test.cpp)

target_link_libraries(dsl_tests PRIVATE
  dsl::dsl
  GTest::gtest_main
  rapidcheck_gtest
  dsl_warnings)

target_compile_definitions(dsl_tests PRIVATE
  DSL_EXAMPLES_DIR="${PROJECT_SOURCE_DIR}/examples")

gtest_discover_tests(dsl_tests)
