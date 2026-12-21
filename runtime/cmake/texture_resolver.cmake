include_guard(GLOBAL)

include(${CMAKE_CURRENT_LIST_DIR}/glad.cmake)

add_library(creact_texture_resolver OBJECT
        src/render/generated_images.cpp
        src/render/gif/gif_decoder.cpp
        src/render/gif/gif_lzw.cpp
        src/render/gif/gif_scan.cpp
        src/render/image_decode.cpp
        src/render/texture_resolver.cpp
)
target_link_libraries(creact_texture_resolver PUBLIC creact_core creact_assets PRIVATE creact::stb)
if (CREACT_TEXTURE_RESOLVER_SDL3GPU)
    target_sources(creact_texture_resolver PRIVATE src/render/backend/sdlgpu/texture_resolver.cpp)
    target_compile_definitions(creact_texture_resolver PUBLIC CREACT_HAS_SDLGPU_TEXTURE_RESOLVER=1)
    target_link_libraries(creact_texture_resolver PUBLIC SDL3::SDL3)
endif ()
if (CREACT_TEXTURE_RESOLVER_OPENGL)
    target_sources(creact_texture_resolver PRIVATE src/render/backend/gl/texture_resolver.cpp)
    target_compile_definitions(creact_texture_resolver PUBLIC CREACT_HAS_GL_TEXTURE_RESOLVER=1)
    _creact_use_glad(creact_texture_resolver PUBLIC)
endif ()
target_link_libraries(creact_render PUBLIC creact_texture_resolver)
