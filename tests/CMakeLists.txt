include(GoogleTest)

add_executable(dsl_tests
  version_test.cpp
  check_test.cpp
  interpreter_test.cpp
  property_test.cpp
  examples_test.cpp
  api_test.cpp
  build/flags_test.cpp)

target_link_libraries(dsl_tests PRIVATE
  dsl::dsl
  GTest::gtest_main
  rapidcheck_gtest
  dsl_warnings)

target_compile_definitions(dsl_tests PRIVATE
  DSL_EXAMPLES_DIR="${PROJECT_SOURCE_DIR}/examples")

gtest_discover_tests(dsl_tests)

set(DslCheckFixtures ${CMAKE_CURRENT_SOURCE_DIR}/fixtures)
set(DslCheckScript ${CMAKE_CURRENT_SOURCE_DIR}/cli_test.cmake)

function(addDslCheckTest Name ExpectedExit)
  cmake_parse_arguments(Test "PRINT" "CLI_FILE;STDIN_FILE;EXPECT_STDOUT_FILE;EXPECT_STDERR_REGEX" "" ${ARGN})
  set(TestArgs
    "-DDSL_CHECK=$<TARGET_FILE:dsl_check>"
    "-DEXPECT_EXIT=${ExpectedExit}")
  if(Test_PRINT)
    list(APPEND TestArgs "-DPRINT_MODE=ON")
  endif()
  if(Test_CLI_FILE)
    list(APPEND TestArgs "-DCLI_FILE=${Test_CLI_FILE}")
  endif()
  if(Test_STDIN_FILE)
    list(APPEND TestArgs "-DSTDIN_FILE=${Test_STDIN_FILE}")
  endif()
  if(Test_EXPECT_STDOUT_FILE)
    list(APPEND TestArgs "-DEXPECT_STDOUT_FILE=${Test_EXPECT_STDOUT_FILE}")
  endif()
  if(DEFINED Test_EXPECT_STDERR_REGEX)
    list(APPEND TestArgs "-DEXPECT_STDERR_REGEX=${Test_EXPECT_STDERR_REGEX}")
  endif()
  add_test(NAME "${Name}"
    COMMAND "${CMAKE_COMMAND}" ${TestArgs} -P "${DslCheckScript}")
endfunction()

addDslCheckTest(DslCheck.ValidFile 0
  CLI_FILE "${DslCheckFixtures}/cli_valid.dsl")
addDslCheckTest(DslCheck.ValidStdin 0
  STDIN_FILE "${DslCheckFixtures}/cli_valid.dsl")
addDslCheckTest(DslCheck.WarningDoesNotFail 0
  CLI_FILE "${DslCheckFixtures}/cli_warning.dsl"
  EXPECT_STDERR_REGEX "^2:[0-9]+ L001 ")
addDslCheckTest(DslCheck.TypeErrorFails 1
  CLI_FILE "${DslCheckFixtures}/cli_type_error.dsl"
  EXPECT_STDERR_REGEX "^2:[0-9]+ E-TYPE ")
addDslCheckTest(DslCheck.PrintFormatsFile 0 PRINT
  CLI_FILE "${DslCheckFixtures}/cli_unformatted.dsl"
  EXPECT_STDOUT_FILE "${DslCheckFixtures}/cli_print_expected.dsl")
addDslCheckTest(DslCheck.PrintRejectsSyntaxError 1 PRINT
  CLI_FILE "${DslCheckFixtures}/cli_syntax_error.dsl"
  EXPECT_STDERR_REGEX "^1:[0-9]+ E-SYN ")
addDslCheckTest(DslCheck.MissingFile 2
  CLI_FILE "${DslCheckFixtures}/does_not_exist.dsl"
  EXPECT_STDERR_REGEX "не удалось открыть файл")
