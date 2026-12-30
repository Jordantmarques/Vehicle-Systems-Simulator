cmake_minimum_required(VERSION 3.25)
project(vss VERSION 0.2.0 LANGUAGES CXX)

# Contract C2.6 §1: C++20, MSVC /fp:precise, no fast-math, single-threaded, deterministic.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Shipped builds keep this OFF. Test builds (ctest) need ON: it allows @0 test component
# types, loaded only from packages under core/tests/ (contract C2.6 §5).
option(VSS_TEST_COMPONENTS "Allow test-only component types from core/tests packages" OFF)

if(MSVC)
  add_compile_options(/fp:precise /W4 /permissive- /utf-8 /EHsc /Zc:__cplusplus)
else()
  add_compile_options(-ffp-contract=off -fno-fast-math -Wall -Wextra)
endif()

add_subdirectory(core)
add_subdirectory(cli)

if(VSS_TEST_COMPONENTS)
  enable_testing()
  add_subdirectory(core/tests)
endif()
