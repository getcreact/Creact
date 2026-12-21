if (NOT TARGET SDL3::SDL3)
    return()
endif ()

set(CREACT_SMOKE_SKIP_EXIT_CODE 77)
set(_creact_smoke_shared_sources
        backend_gl.cpp
        backend_gpu.cpp
        backends.cpp
        bundle_files.cpp
        cli.cpp
        console_streams.cpp
        log.cpp
)

add_executable(creact_smoke main.cpp window_loop.cpp window_scaling.cpp ${_creact_smoke_shared_sources})
add_executable(creact_smoke_headless headless.cpp ${_creact_smoke_shared_sources})
add_executable(creact_smoke_offscreen offscreen.cpp gpu_capture.cpp offscreen_verify.cpp ${_creact_smoke_shared_sources})

set(_creact_smoke_targets creact_smoke creact_smoke_headless creact_smoke_offscreen)
foreach (_creact_smoke_target IN LISTS _creact_smoke_targets)
    target_link_libraries(${_creact_smoke_target} PRIVATE
            creact creact_module_browser_layout creact_module_svg_raster SDL3::SDL3)
    target_include_directories(${_creact_smoke_target} PRIVATE ${PROJECT_SOURCE_DIR}/runtime/include)
    target_compile_definitions(${_creact_smoke_target} PRIVATE
            CREACT_SMOKE_SKIP_EXIT_CODE=${CREACT_SMOKE_SKIP_EXIT_CODE})
endforeach ()
target_link_libraries(creact_smoke_offscreen PRIVATE creact::stb)

set_target_properties(creact_smoke PROPERTIES WIN32_EXECUTABLE TRUE)

creact_stage_runtime_dlls_for(${_creact_smoke_targets})
creact_stage_shaders_for(${_creact_smoke_targets})

set(CREACT_SMOKE_ASSETS_ROOT ""
        CACHE PATH
        "Assets root (a built creact app bundle) the registered smoke tests run against. Empty leaves them unregistered")

if (CREACT_SMOKE_ASSETS_ROOT STREQUAL "")
    message(STATUS
            "creact: CREACT_SMOKE_ASSETS_ROOT is empty, so creact_smoke_headless and "
            "creact_smoke_offscreen are built but not registered with CTest. Set "
            "-DCREACT_SMOKE_ASSETS_ROOT=<dir> to a bundle built by vite-plugin-creact "
            "to register them.")
    return()
endif ()

add_test(NAME creact_smoke_headless
        COMMAND creact_smoke_headless "${CREACT_SMOKE_ASSETS_ROOT}")
set_tests_properties(creact_smoke_headless PROPERTIES
        SKIP_RETURN_CODE ${CREACT_SMOKE_SKIP_EXIT_CODE}
        TIMEOUT 300
        LABELS smoke)

if (CREACT_BACKEND_SDL3GPU)
    add_test(NAME creact_smoke_offscreen
            COMMAND creact_smoke_offscreen
            "${CREACT_SMOKE_ASSETS_ROOT}"
            "${CMAKE_CURRENT_BINARY_DIR}/creact_smoke_offscreen.png"
            --screen 0
            --require-content)
    set_tests_properties(creact_smoke_offscreen PROPERTIES
            SKIP_RETURN_CODE ${CREACT_SMOKE_SKIP_EXIT_CODE}
            TIMEOUT 300
            LABELS smoke)
endif ()
