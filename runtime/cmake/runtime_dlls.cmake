include_guard(GLOBAL)

function(creact_collect_runtime_dlls OUT_SOURCES)
    set(_sources "")

    if (WIN32 AND TARGET SDL3-shared)
        list(APPEND _sources $<TARGET_FILE:SDL3-shared>)
    endif ()

    if (WIN32 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        get_filename_component(_toolchain_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
        file(GLOB _gnu_dlls
                "${_toolchain_bin}/libgcc_s_*.dll"
                "${_toolchain_bin}/libstdc++-*.dll"
                "${_toolchain_bin}/libwinpthread-*.dll")
        if (_gnu_dlls)
            list(APPEND _sources ${_gnu_dlls})
        else ()
            message(STATUS
                    "creact: no GNU runtime DLLs found in ${_toolchain_bin}; "
                    "executables may need them on PATH")
        endif ()
    endif ()

    set(${OUT_SOURCES} "${_sources}" PARENT_SCOPE)
endfunction()

function(creact_stage_runtime_dlls_for)
    set(_targets ${ARGN})
    if (NOT _targets)
        return()
    endif ()

    creact_collect_runtime_dlls(_sources)
    if (NOT _sources)
        return()
    endif ()

    list(GET _targets 0 _anchor)
    if (NOT TARGET ${_anchor})
        return()
    endif ()

    set(_stage_target ${_anchor}_runtime_dlls)
    if (NOT TARGET ${_stage_target})
        set(_stamp
                "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/${_anchor}_runtime_dlls_$<CONFIG>.stamp")
        add_custom_command(
                OUTPUT "${_stamp}"
                COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${_anchor}>"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${_sources}
                "$<TARGET_FILE_DIR:${_anchor}>"
                COMMAND ${CMAKE_COMMAND} -E touch "${_stamp}"
                DEPENDS ${_sources}
                COMMENT "creact: staging runtime DLLs next to $<TARGET_FILE_NAME:${_anchor}>"
                VERBATIM
        )
        add_custom_target(${_stage_target} DEPENDS "${_stamp}")
    endif ()

    foreach (_t IN LISTS _targets)
        if (TARGET ${_t})
            add_dependencies(${_t} ${_stage_target})
        endif ()
    endforeach ()
endfunction()
