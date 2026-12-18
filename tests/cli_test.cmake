if(NOT DEFINED DSL_CHECK OR NOT DEFINED EXPECT_EXIT)
  message(FATAL_ERROR "Не заданы DSL_CHECK или EXPECT_EXIT")
endif()

set(CliArgs)
if(PRINT_MODE)
  list(APPEND CliArgs "--print")
endif()
if(DEFINED CLI_FILE AND NOT CLI_FILE STREQUAL "")
  list(APPEND CliArgs "${CLI_FILE}")
endif()

set(StdinArgs)
if(DEFINED STDIN_FILE AND NOT STDIN_FILE STREQUAL "")
  list(APPEND StdinArgs INPUT_FILE "${STDIN_FILE}")
endif()

execute_process(
  COMMAND "${DSL_CHECK}" ${CliArgs}
  ${StdinArgs}
  RESULT_VARIABLE Result
  OUTPUT_VARIABLE StandardOutput
  ERROR_VARIABLE StandardError)

if(NOT "${Result}" STREQUAL "${EXPECT_EXIT}")
  message(FATAL_ERROR
    "Ожидался код возврата ${EXPECT_EXIT}, получен «${Result}»\n"
    "stdout:\n${StandardOutput}\nstderr:\n${StandardError}")
endif()

if(DEFINED EXPECT_STDOUT_FILE AND NOT EXPECT_STDOUT_FILE STREQUAL "")
  file(READ "${EXPECT_STDOUT_FILE}" ExpectedStandardOutput)
  if(NOT StandardOutput STREQUAL ExpectedStandardOutput)
    message(FATAL_ERROR
      "Неожиданный stdout\nожидалось:\n${ExpectedStandardOutput}\n"
      "получено:\n${StandardOutput}")
  endif()
elseif(NOT StandardOutput STREQUAL "")
  message(FATAL_ERROR "Ожидался пустой stdout, получено:\n${StandardOutput}")
endif()

if(DEFINED EXPECT_STDERR_REGEX AND NOT EXPECT_STDERR_REGEX STREQUAL "")
  if(NOT StandardError MATCHES "${EXPECT_STDERR_REGEX}")
    message(FATAL_ERROR
      "stderr не соответствует «${EXPECT_STDERR_REGEX}»:\n${StandardError}")
  endif()
elseif(NOT StandardError STREQUAL "")
  message(FATAL_ERROR "Ожидался пустой stderr, получено:\n${StandardError}")
endif()
