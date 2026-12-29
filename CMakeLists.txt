cmake_minimum_required(VERSION 3.25)
project(Parralen VERSION 0.4.8 LANGUAGES CXX C)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(PARRALEN_CORE_ONLY "Build generator tests without Geode" OFF)
if(PARRALEN_CORE_ONLY)
  enable_testing()
  add_executable(parralen-tests tests/core.cpp)
  target_include_directories(parralen-tests PRIVATE src)
  add_executable(parralen-icon-preview tests/icon-preview.cpp)
  target_include_directories(parralen-icon-preview PRIVATE src)
  add_test(NAME generator COMMAND parralen-tests)
  add_executable(parralen-open-benchmark tests/open-benchmark.cpp)
  target_include_directories(parralen-open-benchmark PRIVATE src)
  return()
endif()
if(NOT DEFINED ENV{GEODE_SDK})
  message(FATAL_ERROR "Set GEODE_SDK to the Geode v6.0.0-alpha.1 SDK directory")
endif()
if(NOT TARGET geode-sdk)
  add_subdirectory($ENV{GEODE_SDK} ${CMAKE_BINARY_DIR}/geode)
endif()
add_library(Parralen SHARED src/main.cpp)
target_compile_definitions(Parralen PRIVATE GEODE_MOD_ID="bryce.parralen")
setup_geode_mod(Parralen DONT_INSTALL)



















