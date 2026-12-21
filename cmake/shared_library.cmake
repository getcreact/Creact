include_guard(GLOBAL)

if (NOT CREACT_BUILD_SHARED)
    return()
endif ()

if (CREACT_BUILD_TESTS OR CREACT_BUILD_BENCH)
    message(FATAL_ERROR
            "creact: CREACT_BUILD_SHARED exports only the public API, and the unit tests and bench link "
            "internal symbols. Turn off CREACT_BUILD_TESTS and CREACT_BUILD_BENCH.")
endif ()

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_C_VISIBILITY_PRESET hidden)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

if (NOT DEFINED SDL_SHARED AND NOT DEFINED SDL_STATIC)
    set(SDL_SHARED ON)
    set(SDL_STATIC OFF)
endif ()
set(SDL_INSTALL ON)
set(SDL_RELOCATABLE ON)
set(QJS_ENABLE_INSTALL OFF CACHE BOOL "creact links QuickJS into its shared library, so QuickJS installs nothing" FORCE)
