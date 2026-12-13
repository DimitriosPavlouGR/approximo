# Works both ways:
#   from the repo root:   cmake -S . -B build        (examples built by default)
#   from examples/ alone: cmake -S examples -B build   (pulls in the root project for the library)
cmake_minimum_required(VERSION 3.25)

if(NOT TARGET approximo::approximo)
    project(approximo_examples LANGUAGES CXX)
    set(APPROXIMO_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
    set(APPROXIMO_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)   # root must not add examples/ again
    set(APPROXIMO_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
    set(APPROXIMO_BUILD_DOCS       OFF CACHE BOOL "" FORCE)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/.. ${CMAKE_CURRENT_BINARY_DIR}/approximo)
endif()

# One executable per example file: examples/<name>.cpp -> <name>
set(APPROXIMO_EXAMPLES
    set_cover_greedy
    set_cover_lp_rounding
    knapsack_greedy
    vertex_cover_matching
    vertex_cover_lp_rounding
    independent_set_greedy
)

foreach(example ${APPROXIMO_EXAMPLES})
    add_executable(${example} ${example}.cpp)
    target_link_libraries(${example} PRIVATE approximo::approximo)
    target_compile_options(${example} PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra -Wpedantic>
        $<$<CXX_COMPILER_ID:MSVC>:/W4>)
endforeach()
