include_guard(GLOBAL)

include(${CMAKE_CURRENT_LIST_DIR}/shader_tools.cmake)

function(_creact_format_extension FMT OUT_EXT)
    if (FMT STREQUAL "SPIRV")
        set(${OUT_EXT} "spv" PARENT_SCOPE)
    elseif (FMT STREQUAL "DXIL")
        set(${OUT_EXT} "dxil" PARENT_SCOPE)
    elseif (FMT STREQUAL "DXBC")
        set(${OUT_EXT} "dxbc" PARENT_SCOPE)
    elseif (FMT STREQUAL "MSL")
        set(${OUT_EXT} "msl" PARENT_SCOPE)
    else ()
        message(FATAL_ERROR "creact_compile_shaders: unknown format '${FMT}'")
    endif ()
endfunction()

function(_creact_default_shader_formats OUT_VAR)
    if (CREACT_SHADER_FORMATS)
        set(${OUT_VAR} ${CREACT_SHADER_FORMATS} PARENT_SCOPE)
    elseif (APPLE)
        set(${OUT_VAR} SPIRV MSL PARENT_SCOPE)
    elseif (UNIX)
        set(${OUT_VAR} SPIRV PARENT_SCOPE)
    else ()
        set(${OUT_VAR} SPIRV DXIL DXBC PARENT_SCOPE)
    endif ()
endfunction()

function(_creact_plan_shader_compilers FORMATS OUT_FORMATS)
    _creact_find_shadercross(_shadercross)
    set(_planned "")
    set(_skipped "")
    foreach (_fmt IN LISTS FORMATS)
        if (_shadercross)
            set(_kind shadercross)
            set(_exe "${_shadercross}")
        else ()
            _creact_fallback_compiler("${_fmt}" _kind _exe)
        endif ()

        if (_kind)
            list(APPEND _planned "${_fmt}")
            set(_creact_shader_kind_${_fmt} "${_kind}" PARENT_SCOPE)
            set(_creact_shader_exe_${_fmt} "${_exe}" PARENT_SCOPE)
            message(STATUS "creact: ${_fmt} shaders compiled with ${_kind} = ${_exe}")
        else ()
            list(APPEND _skipped "${_fmt}")
        endif ()
    endforeach ()

    _creact_report_skipped_formats("${_planned}" "${_skipped}")
    set(${OUT_FORMATS} "${_planned}" PARENT_SCOPE)
endfunction()

function(_creact_report_skipped_formats PLANNED SKIPPED)
    if (NOT SKIPPED)
        return()
    endif ()

    _creact_primary_shader_format(_primary)
    if (NOT PLANNED OR "${_primary}" IN_LIST SKIPPED)
        message(WARNING
                "creact_compile_shaders: no compiler for ${SKIPPED}. An SDL3 GPU host on a driver "
                "that needs it fails to create.\n"
                "  Install the SDL3 shadercross CLI (-DCREACT_SHADERCROSS_EXE=...), or the\n"
                "  per-format fallbacks: dxc/fxc from the Windows SDK for DXIL/DXBC, glslc\n"
                "  from the Vulkan SDK for SPIR-V, glslc plus spirv-cross for MSL\n"
                "  (brew install shaderc spirv-cross). See https://getcreact.com/docs/integration/shaders.")
    else ()
        message(STATUS
                "creact: no compiler for ${SKIPPED}, skipping it. ${_primary} covers this "
                "platform's default SDL3 GPU driver.")
    endif ()
endfunction()

function(_creact_shader_command KIND EXE FMT SOURCE_DIR STEM STAGE OUT OUT_CMD OUT_INPUT)
    if (STAGE STREQUAL "vert")
        set(_profile vs)
        set(_stage_arg vertex)
    else ()
        set(_profile ps)
        set(_stage_arg fragment)
    endif ()

    if (KIND STREQUAL "glslc")
        set(_input "${SOURCE_DIR}/${STEM}.glsl")
        set(_cmd "${EXE}" "-fshader-stage=${STAGE}" "${_input}" -o "${OUT}" --target-env=vulkan1.0)
    elseif (KIND STREQUAL "dxc")
        set(_input "${SOURCE_DIR}/${STEM}.hlsl")
        set(_cmd "${EXE}" -nologo -T "${_profile}_6_0" -E main -Fo "${OUT}" "${_input}")
    elseif (KIND STREQUAL "spirv-cross")
        set(_input "${SOURCE_DIR}/${STEM}.glsl")
        set(_spv "${CMAKE_CURRENT_BINARY_DIR}/msl-spirv/${STEM}.spv")
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/msl-spirv")
        set(_cmd "${CREACT_GLSLC_EXE}" "-fshader-stage=${STAGE}" "${_input}" -o "${_spv}"
                --target-env=vulkan1.0
                COMMAND "${EXE}" "${_spv}" --msl --msl-version 20100 --msl-decoration-binding --output "${OUT}")
    elseif (KIND STREQUAL "fxc")
        set(_input "${SOURCE_DIR}/${STEM}.hlsl")
        set(_cmd "${EXE}" -nologo -T "${_profile}_5_1" -E main -Fo "${OUT}" "${_input}")
    else ()
        set(_input "${SOURCE_DIR}/${STEM}.hlsl")
        set(_cmd "${EXE}" "${_input}" -s HLSL -d "${FMT}" -t "${_stage_arg}" -e main -o "${OUT}")
    endif ()
    set(${OUT_CMD} "${_cmd}" PARENT_SCOPE)
    set(${OUT_INPUT} "${_input}" PARENT_SCOPE)
endfunction()

function(_creact_add_shader_commands FMT SOURCE_DIR OUTPUT_DIR SOURCES OUT_OUTPUTS)
    _creact_format_extension("${FMT}" _ext)
    set(_kind "${_creact_shader_kind_${FMT}}")
    set(_exe "${_creact_shader_exe_${FMT}}")
    set(_exe_dependency "")
    if (IS_ABSOLUTE "${_exe}" AND EXISTS "${_exe}")
        set(_exe_dependency "${_exe}")
    endif ()

    set(_outputs "")
    foreach (_src IN LISTS SOURCES)
        string(REGEX REPLACE "\\.hlsl$" "" _stem "${_src}")
        string(REGEX REPLACE "^.*\\.([^.]+)$" "\\1" _stage "${_stem}")
        set(_out "${OUTPUT_DIR}/${_stem}.${_ext}")
        _creact_shader_command("${_kind}" "${_exe}" "${FMT}" "${SOURCE_DIR}" "${_stem}" "${_stage}" "${_out}"
                _cmd _input)
        add_custom_command(
                OUTPUT "${_out}"
                COMMAND ${_cmd}
                DEPENDS "${_input}" ${_exe_dependency}
                COMMENT "creact: compiling ${_stem} -> ${_stem}.${_ext} (${_kind})"
                VERBATIM
        )
        list(APPEND _outputs "${_out}")
    endforeach ()
    set(${OUT_OUTPUTS} "${_outputs}" PARENT_SCOPE)
endfunction()

function(_creact_stage_shaders_next_to TARGET OUTPUT_DIR)
    get_target_property(_target_type ${TARGET} TYPE)
    if (_target_type STREQUAL "OBJECT_LIBRARY"
            OR _target_type STREQUAL "INTERFACE_LIBRARY"
            OR _target_type STREQUAL "STATIC_LIBRARY")
        return()
    endif ()

    add_custom_command(TARGET ${TARGET} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:${TARGET}>/shaders"
            COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${OUTPUT_DIR}"
            "$<TARGET_FILE_DIR:${TARGET}>/shaders"
            COMMENT "creact: staging shaders next to $<TARGET_FILE_NAME:${TARGET}>"
            VERBATIM
    )
endfunction()

function(creact_compile_shaders TARGET)
    if (NOT CREACT_BACKEND_SDL3GPU)
        message(STATUS
                "creact: no backend consumes compiled shader blobs, so not looking for shader compilers")
        return()
    endif ()

    set(_one_value SOURCE_DIR OUTPUT_DIR)
    cmake_parse_arguments(_csh "" "${_one_value}" "" ${ARGN})

    if (NOT _csh_SOURCE_DIR)
        set(_csh_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/shaders")
    endif ()
    if (NOT _csh_OUTPUT_DIR)
        set(_csh_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")
    endif ()
    _creact_default_shader_formats(_requested_formats)

    _creact_plan_shader_compilers("${_requested_formats}" _formats)
    if (NOT _formats)
        return()
    endif ()

    file(GLOB _shader_sources RELATIVE "${_csh_SOURCE_DIR}"
            "${_csh_SOURCE_DIR}/*.vert.hlsl"
            "${_csh_SOURCE_DIR}/*.frag.hlsl")
    if (NOT _shader_sources)
        message(WARNING "creact_compile_shaders: no .vert.hlsl/.frag.hlsl in ${_csh_SOURCE_DIR}")
        return()
    endif ()

    file(MAKE_DIRECTORY "${_csh_OUTPUT_DIR}")
    set(_all_outputs "")
    set(_extensions "")
    foreach (_fmt IN LISTS _formats)
        _creact_format_extension("${_fmt}" _ext)
        list(APPEND _extensions "${_ext}")
        _creact_add_shader_commands("${_fmt}" "${_csh_SOURCE_DIR}" "${_csh_OUTPUT_DIR}" "${_shader_sources}" _outputs)
        list(APPEND _all_outputs ${_outputs})
    endforeach ()

    set(_driver "${TARGET}_shaders")
    add_custom_target(${_driver} ALL DEPENDS ${_all_outputs})
    add_dependencies(${TARGET} ${_driver})

    _creact_stage_shaders_next_to(${TARGET} "${_csh_OUTPUT_DIR}")

    set_property(TARGET ${TARGET} APPEND PROPERTY CREACT_COMPILED_SHADERS "${_all_outputs}")
    set_property(TARGET ${TARGET} PROPERTY CREACT_COMPILED_SHADERS_DIR "${_csh_OUTPUT_DIR}")
    set_property(TARGET ${TARGET} PROPERTY CREACT_COMPILED_SHADER_EXTENSIONS "${_extensions}")
endfunction()

function(creact_stage_shaders_for)
    set(_one_value FROM ASSETS_ROOT)
    cmake_parse_arguments(_cs "" "${_one_value}" "" ${ARGN})
    set(_targets ${_cs_UNPARSED_ARGUMENTS})
    if (NOT _targets)
        return()
    endif ()
    if (NOT _cs_FROM)
        set(_cs_FROM creact)
    endif ()
    if (NOT TARGET ${_cs_FROM})
        return()
    endif ()
    get_target_property(_shader_files ${_cs_FROM} CREACT_COMPILED_SHADERS)
    if (NOT _shader_files)
        return()
    endif ()

    list(GET _targets 0 _anchor)
    if (NOT TARGET ${_anchor})
        return()
    endif ()

    if (_cs_ASSETS_ROOT)
        set(_assets_root "${_cs_ASSETS_ROOT}")
        string(MAKE_C_IDENTIFIER "${_cs_ASSETS_ROOT}" _slug)
        set(_stage_target ${_anchor}_stage_shaders_${_slug})
        set(_where "${_cs_ASSETS_ROOT}/shaders")
    else ()
        set(_assets_root "$<TARGET_FILE_DIR:${_anchor}>")
        set(_stage_target ${_anchor}_stage_shaders)
        set(_where "next to $<TARGET_FILE_NAME:${_anchor}>")
    endif ()

    if (NOT TARGET ${_stage_target})
        add_custom_target(${_stage_target}
                COMMAND ${CMAKE_COMMAND} -E make_directory
                "${_assets_root}/shaders"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${_shader_files}
                "${_assets_root}/shaders"
                COMMENT "creact: staging shaders to ${_where}"
                VERBATIM
        )
        add_dependencies(${_stage_target} ${_cs_FROM}_shaders)
    endif ()

    foreach (_t IN LISTS _targets)
        if (TARGET ${_t})
            add_dependencies(${_t} ${_stage_target})
        endif ()
    endforeach ()
endfunction()

function(creact_embed_gl_shaders TARGET)
    set(_one_value SOURCE_DIR)
    set(_multi SHADERS)
    cmake_parse_arguments(_egl "" "${_one_value}" "${_multi}" ${ARGN})

    set(_entries "")
    foreach (_stem IN LISTS _egl_SHADERS)
        set(_file "${_egl_SOURCE_DIR}/${_stem}.glsl")
        file(READ "${_file}" _source)
        string(REPLACE "\r" "" _source "${_source}")
        string(APPEND _entries
                "            {\"${_stem}\", R\"creact_glsl(${_source})creact_glsl\"},\n")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_file}")
    endforeach ()

    set(CREACT_EMBEDDED_GL_SHADERS "${_entries}")
    set(_out "${CMAKE_CURRENT_BINARY_DIR}/generated/embedded_gl_shaders.cpp")
    configure_file("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/embedded_gl_shaders.cpp.in" "${_out}" @ONLY)
    target_sources(${TARGET} PRIVATE "${_out}")
endfunction()
