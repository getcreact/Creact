include_guard(GLOBAL)

option(CREACT_SDL_APP_PROFILE
        "Build the vendored SDL3 without the subsystems a pure creact UI app does \
not use (audio, haptic, sensor, camera). Off by default; do not enable when \
creact shares an SDL build with an app that needs them." OFF)

macro(_creact_default_off)
    foreach (_creact_var IN ITEMS ${ARGN})
        if (NOT DEFINED ${_creact_var})
            set(${_creact_var} OFF)
        endif ()
    endforeach ()
endmacro()

macro(_creact_sdl3_defaults)
    if (NOT DEFINED SDL_SHARED AND NOT DEFINED SDL_STATIC)
        set(SDL_SHARED OFF)
        set(SDL_STATIC ON)
    endif ()

    _creact_default_off(SDL_TEST_LIBRARY)

    if (CREACT_SDL_APP_PROFILE)
        _creact_default_off(SDL_AUDIO SDL_HAPTIC SDL_SENSOR SDL_CAMERA)
    endif ()
endmacro()

function(_creact_sdl3_already_provided OUT_VAR)
    if (CREACT_USE_SYSTEM_SDL3 OR TARGET SDL3::SDL3 OR TARGET SDL3-shared OR TARGET SDL3-static)
        set(${OUT_VAR} TRUE PARENT_SCOPE)
    else ()
        set(${OUT_VAR} FALSE PARENT_SCOPE)
    endif ()
endfunction()

function(_creact_check_apple_cmake_floor)
    if (APPLE AND CMAKE_VERSION VERSION_LESS 3.24)
        message(FATAL_ERROR
                "creact: building the vendored SDL3 on Apple platforms needs CMake 3.24 "
                "or newer. You have ${CMAKE_VERSION}.\n"
                "Pick one:\n"
                "  * upgrade CMake\n"
                "  * -DCREACT_USE_SYSTEM_SDL3=true  -- link an already installed SDL3\n"
                "  * -DCREACT_BACKEND_SDL3GPU=false -DCREACT_BACKEND_OPENGL=true  -- the "
                "OpenGL backend needs no SDL3 and builds on 3.21")
    endif ()
endfunction()

function(creact_provide_sdl3)
    _creact_sdl3_already_provided(_provided)

    if (CREACT_SDL_APP_PROFILE AND _provided)
        message(WARNING
                "creact: CREACT_SDL_APP_PROFILE has no effect because SDL3 comes from the "
                "system or the parent project and is used as built.")
    elseif (CREACT_SDL_APP_PROFILE)
        message(STATUS
                "creact: SDL app profile on (audio/haptic/sensor/camera off, "
                "joystick and gamepad left alone)")
    endif ()

    if (NOT _provided)
        _creact_check_apple_cmake_floor()
    endif ()

    creact_grab_dep(
            NAME SDL3
            TARGET SDL3::SDL3
            PRE_FETCH "_creact_sdl3_defaults()"
    )
endfunction()
