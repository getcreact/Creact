include_guard(GLOBAL)

function(_creact_use_glad target scope)
    if (TARGET creact_glad)
        target_link_libraries(${target} ${scope} creact_glad)
    elseif (CREACT_GLAD_INCLUDE_DIR AND EXISTS "${CREACT_GLAD_INCLUDE_DIR}/glad/glad.h")
        target_include_directories(${target} ${scope} "${CREACT_GLAD_INCLUDE_DIR}")
    endif ()
endfunction()
