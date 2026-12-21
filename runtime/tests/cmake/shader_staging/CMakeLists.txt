cmake_minimum_required(VERSION 3.21)
project(creact_shader_staging LANGUAGES NONE)

include("${CREACT_RUNTIME_CMAKE_DIR}/shaders.cmake")

set(_compiled "${CMAKE_BINARY_DIR}/compiled")
file(MAKE_DIRECTORY "${_compiled}")
file(WRITE "${_compiled}/box.vert.spv" "box vertex blob")
file(WRITE "${_compiled}/box.frag.spv" "box fragment blob")

add_custom_target(creact)
add_custom_target(creact_shaders)
set_property(TARGET creact PROPERTY CREACT_COMPILED_SHADERS
        "${_compiled}/box.vert.spv" "${_compiled}/box.frag.spv")
set_property(TARGET creact PROPERTY CREACT_COMPILED_SHADERS_DIR "${_compiled}")

add_custom_target(app ALL)
creact_stage_shaders_for(app ASSETS_ROOT "${CMAKE_BINARY_DIR}/dist")
