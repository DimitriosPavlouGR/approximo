# Works both ways:
#   from the repo root:  cmake -S . -B build        (tests included via add_subdirectory)
#   from tests/ alone:   cmake -S tests -B build    (pulls in the root project for the library)
cmake_minimum_required(VERSION 3.25)

if(NOT TARGET approximo::approximo)
    project(approximo_tests LANGUAGES CXX)
    enable_testing()
    set(APPROXIMO_BUILD_TESTS    OFF CACHE BOOL "" FORCE)   # root must not add tests/ again
    set(APPROXIMO_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(APPROXIMO_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
    set(APPROXIMO_BUILD_DOCS       OFF CACHE BOOL "" FORCE)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/.. ${CMAKE_CURRENT_BINARY_DIR}/approximo)
endif()

include(FetchContent)

# doctest: downloaded at configure time.
FetchContent_Declare(doctest
    URL      https://github.com/doctest/doctest/archive/refs/tags/v2.5.3.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SYSTEM)
set(DOCTEST_NO_INSTALL ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(doctest)

include(${doctest_SOURCE_DIR}/scripts/cmake/doctest.cmake)   # doctest_discover_tests()

# One executable per test file: tests/<name>.cpp -> <name>
set(APPROXIMO_TESTS
    set_cover_problem_test
    set_cover_greedy_test
    set_cover_lp_rounding_test
    knapsack_problem_test
    knapsack_greedy_test
    vertex_cover_problem_test
    vertex_cover_matching_test
    vertex_cover_lp_rounding_test
    independent_set_problem_test
    independent_set_greedy_test
)

foreach(test ${APPROXIMO_TESTS})
    add_executable(${test} ${test}.cpp)
    target_link_libraries(${test} PRIVATE approximo::approximo doctest::doctest)
    target_compile_options(${test} PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra -Wpedantic>
        $<$<CXX_COMPILER_ID:MSVC>:/W4>)
    doctest_discover_tests(${test})   # registers each TEST_CASE with ctest
endforeach()
