include(${CMAKE_CURRENT_LIST_DIR}/../cmake/version.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/../cmake/backend.cmake)

option(CREACT_COMMAND_RING
        "Expose the binary command ring to the JS bundle (off falls back to the JSON encoding)" ON)
option(CREACT_SVG
        "Build creact_module_svg_raster with ThorVG (off: the module installs but svg nodes draw nothing)" ON)

if (CREACT_BACKEND_SDL3GPU AND NOT TARGET SDL3::SDL3)
    if (TARGET SDL3-shared)
        add_library(SDL3::SDL3 ALIAS SDL3-shared)
    elseif (TARGET SDL3-static)
        add_library(SDL3::SDL3 ALIAS SDL3-static)
    else ()
        message(FATAL_ERROR
                "creact requires an SDL3 target. Either turn on CREACT_USE_SYSTEM_SDL3, "
                "or have your parent project provide SDL3-shared / SDL3-static / "
                "SDL3::SDL3 before add_subdirectory(creact/runtime).")
    endif ()
endif ()

include(${CMAKE_CURRENT_SOURCE_DIR}/third_party/CMakeLists.txt)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/diagnostics.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/core.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/assets.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/protocol.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/engine.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/layout.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/render.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/texture_resolver.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/input.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/platform.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/host.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules.cmake)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/runtime_dlls.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/shaders.cmake)
creact_compile_shaders(creact
        SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/shaders
        OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/shaders
)
if (CREACT_BACKEND_OPENGL)
    creact_embed_gl_shaders(creact_render
            SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/shaders
            SHADERS box.vert box.frag text.vert text.frag image.vert image.frag effect.vert effect.frag
    )
endif ()

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/compile_settings.cmake)

if (CREACT_BUILD_SHARED)
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/install.cmake)
endif ()
