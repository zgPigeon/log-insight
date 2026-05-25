cmake_minimum_required(VERSION 3.20)

project(
  log_insight
  VERSION 0.1.0
  LANGUAGES CXX)

include(CTest)
include(FetchContent)

if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/../CLI11/CMakeLists.txt")
  add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../CLI11" "${CMAKE_BINARY_DIR}/_deps/cli11")
else()
  FetchContent_Declare(
    CLI11
    GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
    GIT_TAG v2.6.2)
  FetchContent_MakeAvailable(CLI11)
endif()

add_library(log-insight-core src/LogAnalyzer.cpp)
target_compile_features(log-insight-core PUBLIC cxx_std_17)
target_include_directories(log-insight-core PUBLIC include)

add_executable(log-insight src/main.cpp)
target_compile_features(log-insight PRIVATE cxx_std_17)
target_link_libraries(log-insight PRIVATE CLI11::CLI11 log-insight-core)

if(BUILD_TESTING)
  add_executable(log-insight-unit-tests tests/LogAnalyzerTest.cpp)
  target_link_libraries(log-insight-unit-tests PRIVATE log-insight-core)
  add_test(NAME unit-log-analyzer COMMAND log-insight-unit-tests)

  add_test(NAME smoke-text
           COMMAND log-insight analyze "${CMAKE_CURRENT_SOURCE_DIR}/samples/access.log"
                   --top 3)
  set_tests_properties(smoke-text PROPERTIES PASS_REGULAR_EXPRESSION
                                             "Total lines: 8")

  add_test(NAME smoke-json
           COMMAND log-insight analyze "${CMAKE_CURRENT_SOURCE_DIR}/samples/access.log"
                   --json)
  set_tests_properties(smoke-json PROPERTIES PASS_REGULAR_EXPRESSION
                                             "\"total_lines\": 8")
endif()
