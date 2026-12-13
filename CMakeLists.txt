cmake_minimum_required(VERSION 3.25)

project(approximo
    VERSION 0.1.0
    DESCRIPTION "Approximation algorithms for combinatorial optimization"
    LANGUAGES CXX)

include(FetchContent)

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------

# HiGHS: LP solver used by the LP-based algorithms. Downloaded at configure time.
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)   # let the set() calls below override HiGHS's option() defaults
set(BUILD_SHARED_LIBS       OFF)
set(BUILD_TESTING           OFF)
set(BUILD_EXAMPLES          OFF)
set(BUILD_CXX_EXE           OFF)
set(BUILD_SHARED_EXTRAS_LIB OFF)
set(ZLIB                    OFF)
set(FAST_BUILD              ON)
FetchContent_Declare(highs
    URL https://github.com/ERGO-Code/HiGHS/archive/refs/tags/v1.16.1.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SYSTEM)   # treat its headers as system headers: no warnings from them
FetchContent_MakeAvailable(highs)

# ---------------------------------------------------------------------------
# Library (header-only; links HiGHS for the LP-based algorithms)
# ---------------------------------------------------------------------------

add_library(approximo INTERFACE)
add_library(approximo::approximo ALIAS approximo)
target_include_directories(approximo INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_compile_features(approximo INTERFACE cxx_std_20)
target_link_libraries(approximo INTERFACE highs::highs)

# ---------------------------------------------------------------------------
# Tests, examples, benchmarks and docs (on by default only when this is the top-level project)
# ---------------------------------------------------------------------------

option(APPROXIMO_BUILD_TESTS      "Build the approximo tests"             ${PROJECT_IS_TOP_LEVEL})
option(APPROXIMO_BUILD_EXAMPLES   "Build the approximo examples"          ${PROJECT_IS_TOP_LEVEL})
option(APPROXIMO_BUILD_BENCHMARKS "Build the approximo benchmarks"        ${PROJECT_IS_TOP_LEVEL})
option(APPROXIMO_BUILD_DOCS       "Add the 'docs' target (needs Doxygen)" ${PROJECT_IS_TOP_LEVEL})

if(APPROXIMO_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(APPROXIMO_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(APPROXIMO_BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()

if(APPROXIMO_BUILD_DOCS)
    add_subdirectory(docs)
endif()
