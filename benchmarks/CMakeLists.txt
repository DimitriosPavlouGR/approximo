# Benchmarks: compare every algorithm of a problem on generated instances of growing size.
#
# Works both ways:
#   from the repo root:     cmake -S . -B build              (built by default)
#   from benchmarks/ alone: cmake -S benchmarks -B build     (pulls in the root project)
#
# Timings are only meaningful in a Release build (the default, unless you set another).
cmake_minimum_required(VERSION 3.25)

if(NOT TARGET approximo::approximo)
    project(approximo_benchmarks LANGUAGES CXX)
    set(APPROXIMO_BUILD_TESTS      OFF CACHE BOOL "" FORCE)
    set(APPROXIMO_BUILD_EXAMPLES   OFF CACHE BOOL "" FORCE)
    set(APPROXIMO_BUILD_DOCS       OFF CACHE BOOL "" FORCE)
    set(APPROXIMO_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)   # root must not add benchmarks/ again
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/.. ${CMAKE_CURRENT_BINARY_DIR}/approximo)
endif()

if(CMAKE_BUILD_TYPE AND NOT CMAKE_BUILD_TYPE MATCHES "^(Release|RelWithDebInfo)$")
    message(WARNING "approximo: benchmarks in a ${CMAKE_BUILD_TYPE} build; timings will not be representative")
endif()

# One executable per benchmark file: benchmarks/<name>.cpp -> <name>
set(APPROXIMO_BENCHMARKS
    set_cover_benchmark
    knapsack_benchmark
    vertex_cover_benchmark
    independent_set_benchmark
)

foreach(benchmark ${APPROXIMO_BENCHMARKS})
    add_executable(${benchmark} ${benchmark}.cpp)
    target_link_libraries(${benchmark} PRIVATE approximo::approximo)
    target_compile_options(${benchmark} PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra -Wpedantic>
        $<$<CXX_COMPILER_ID:MSVC>:/W4>)
endforeach()
