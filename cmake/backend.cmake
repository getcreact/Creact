include_guard(GLOBAL)

if (NINTENDO_SWITCH)
    set(_creact_default_sdl3gpu false)
    set(_creact_default_opengl false)
elseif (IOS)
    set(_creact_default_sdl3gpu true)
    set(_creact_default_opengl false)
else ()
    set(_creact_default_sdl3gpu true)
    set(_creact_default_opengl true)
endif ()

option(CREACT_BACKEND_SDL3GPU "Build SDL3 GPU backend" ${_creact_default_sdl3gpu})
option(CREACT_BACKEND_OPENGL "Build OpenGL backend" ${_creact_default_opengl})

set(CREACT_GLAD_INCLUDE_DIR "" CACHE PATH "Directory containing glad/glad.h for the OpenGL backend")

get_filename_component(CREACT_GLAD_VENDORED_INCLUDE_DIR
        "${CMAKE_CURRENT_LIST_DIR}/../runtime/third_party/glad/include" ABSOLUTE)

set(CREACT_GLAD_VENDORED FALSE)
if (NOT CREACT_GLAD_INCLUDE_DIR AND EXISTS "${CREACT_GLAD_VENDORED_INCLUDE_DIR}/glad/glad.h")
    set(CREACT_GLAD_INCLUDE_DIR "${CREACT_GLAD_VENDORED_INCLUDE_DIR}"
            CACHE PATH "Directory containing glad/glad.h for the OpenGL backend" FORCE)
endif ()
if (CREACT_GLAD_INCLUDE_DIR STREQUAL CREACT_GLAD_VENDORED_INCLUDE_DIR)
    set(CREACT_GLAD_VENDORED TRUE)
endif ()

set(CREACT_ACTIVE_BACKENDS "" CACHE INTERNAL "")

include(${CMAKE_CURRENT_LIST_DIR}/dependencies.cmake)

function(creact_register_backend name)
    list(APPEND CREACT_ACTIVE_BACKENDS ${name})
    set(CREACT_ACTIVE_BACKENDS ${CREACT_ACTIVE_BACKENDS} CACHE INTERNAL "")
    message(STATUS "creact: backend = ${name}")
endfunction()

include(${CMAKE_CURRENT_LIST_DIR}/sdl3.cmake)

if (CREACT_BACKEND_SDL3GPU)
    creact_provide_sdl3()
    creact_register_backend(SDL3GPU)
endif ()

if (CREACT_BACKEND_OPENGL)
    creact_register_backend(OPENGL)
endif ()

if (NOT CREACT_ACTIVE_BACKENDS)
    message(STATUS
            "creact: no built-in backend, so the app must register an external one "
            "(such as creact-nx) and ask for CREACT_RENDER_BACKEND_EXTERNAL")
endif ()

if (CREACT_BACKEND_SDL3GPU OR CREACT_BACKEND_OPENGL)
    set(_creact_default_texture_resolver ON)
else ()
    set(_creact_default_texture_resolver OFF)
endif ()

option(CREACT_TEXTURE_RESOLVER
        "Build creact::SdlGpuTextureResolver / creact::GlTextureResolver, the stb_image decoder behind <image> on SDL3 GPU and OpenGL. Off removes it; <image> then draws only what CreateInfo::resolveNativeTexture / resolveGLTexture return."
        ${_creact_default_texture_resolver})

if (CREACT_TEXTURE_RESOLVER AND CREACT_BACKEND_SDL3GPU)
    set(CREACT_TEXTURE_RESOLVER_SDL3GPU TRUE)
else ()
    set(CREACT_TEXTURE_RESOLVER_SDL3GPU FALSE)
endif ()

if (CREACT_TEXTURE_RESOLVER AND CREACT_BACKEND_OPENGL)
    set(CREACT_TEXTURE_RESOLVER_OPENGL TRUE)
else ()
    set(CREACT_TEXTURE_RESOLVER_OPENGL FALSE)
endif ()
