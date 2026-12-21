cmake_minimum_required(VERSION 3.21)

include(cmake/version.cmake)

project(creact
        VERSION ${CREACT_VERSION}
        DESCRIPTION "React renderer for native GPU apps"
        LANGUAGES C CXX
)

if (CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CREACT_STANDALONE TRUE)
else ()
    set(CREACT_STANDALONE FALSE)
endif ()

option(CREACT_BUILD_SHARED
        "Build creact as a shared library with install rules and a find_package(creact) package" OFF)

if (CREACT_STANDALONE AND NOT CREACT_BUILD_SHARED)
    set(_creact_tests_default ON)
else ()
    set(_creact_tests_default OFF)
endif ()

option(CREACT_BUILD_TESTS "Build creact unit and smoke tests" ${_creact_tests_default})
option(CREACT_BUILD_BENCH
        "Build the creact_bench frame cost and memory harness (adds timing probes to the library)" OFF)
option(CREACT_USE_SYSTEM_SDL3 "Use system-installed SDL3 (find_package)" OFF)

message(STATUS "creact ${CREACT_VERSION} - standalone=${CREACT_STANDALONE}")

include(cmake/sanitizers.cmake)
include(cmake/shared_library.cmake)
include(cmake/backend.cmake)
add_subdirectory(runtime)

if (CREACT_BUILD_BENCH)
    add_subdirectory(runtime/bench)
endif ()

if (CREACT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(runtime/tests/unit)
    add_subdirectory(runtime/tests/smoke)
endif ()
