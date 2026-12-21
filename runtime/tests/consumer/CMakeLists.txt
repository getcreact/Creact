cmake_minimum_required(VERSION 3.21)

project(creact_consumer LANGUAGES C CXX)

set(CREACT_CONSUMER_VIA "add_subdirectory" CACHE STRING
        "How this project pulls creact in: add_subdirectory or FetchContent")
set_property(CACHE CREACT_CONSUMER_VIA PROPERTY STRINGS add_subdirectory FetchContent)

get_filename_component(_creact_checkout "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(CREACT_CONSUMER_CREACT_DIR "${_creact_checkout}" CACHE PATH "The creact checkout to consume")

if (SDL_SHARED AND DEFINED SDL_STATIC AND NOT SDL_STATIC)
    set(_asked_for_shared_sdl3 TRUE)
else ()
    set(_asked_for_shared_sdl3 FALSE)
endif ()

if (CREACT_CONSUMER_VIA STREQUAL "add_subdirectory")
    add_subdirectory("${CREACT_CONSUMER_CREACT_DIR}" "${CMAKE_BINARY_DIR}/_creact" EXCLUDE_FROM_ALL)
elseif (CREACT_CONSUMER_VIA STREQUAL "FetchContent")
    include(FetchContent)
    FetchContent_Declare(creact SOURCE_DIR "${CREACT_CONSUMER_CREACT_DIR}")
    FetchContent_MakeAvailable(creact)
else ()
    message(FATAL_ERROR "CREACT_CONSUMER_VIA must be add_subdirectory or FetchContent")
endif ()

if (_asked_for_shared_sdl3 AND (TARGET SDL3-static OR NOT TARGET SDL3-shared))
    message(FATAL_ERROR "creact overrode -DSDL_SHARED=ON -DSDL_STATIC=OFF")
endif ()

add_executable(creact_consumer main.cpp)
target_link_libraries(creact_consumer PRIVATE creact::creact creact::module_browser_layout)
creact_stage_runtime_dlls_for(creact_consumer)

enable_testing()
add_test(NAME creact_consumer COMMAND creact_consumer)
