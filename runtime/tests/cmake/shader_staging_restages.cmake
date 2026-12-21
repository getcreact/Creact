set(_source "${CMAKE_CURRENT_LIST_DIR}/shader_staging")
set(_build "${WORK_DIR}/shader_staging")
set(_staged "${_build}/dist/shaders")

function(_creact_run_cmake)
    execute_process(COMMAND ${CMAKE_COMMAND} ${ARGN} RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out)
    if (NOT _rc EQUAL 0)
        message(FATAL_ERROR "cmake ${ARGN} failed:\n${_out}")
    endif ()
endfunction()

function(_creact_expect_staged STEP)
    foreach (_blob box.vert.spv box.frag.spv)
        if (NOT EXISTS "${_staged}/${_blob}")
            message(FATAL_ERROR "${STEP}: ${_blob} is not staged in ${_staged}")
        endif ()
    endforeach ()
endfunction()

file(REMOVE_RECURSE "${_build}")
_creact_run_cmake(-S "${_source}" -B "${_build}" -G "${GENERATOR}"
        "-DCREACT_RUNTIME_CMAKE_DIR=${CMAKE_CURRENT_LIST_DIR}/../../cmake")
_creact_run_cmake(--build "${_build}" --config Release)
_creact_expect_staged("first build")

file(REMOVE_RECURSE "${_build}/dist")
_creact_run_cmake(--build "${_build}" --config Release)
_creact_expect_staged("build after emptying dist")
