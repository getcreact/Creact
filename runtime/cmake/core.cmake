include_guard(GLOBAL)

add_library(creact_core OBJECT
        src/core/grapheme.cpp
        src/core/json_scan.cpp
        src/core/json_tree.cpp
        src/core/strtod.cpp
        src/core/utf8.cpp
        src/core/utf8_path.cpp
)
target_include_directories(creact_core PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_link_libraries(creact_core PUBLIC creact_diagnostics)

foreach (_creact_backend IN LISTS CREACT_ACTIVE_BACKENDS)
    target_compile_definitions(creact_core PUBLIC CREACT_BACKEND_${_creact_backend}=1)
endforeach ()

if (CREACT_BACKEND_SDL3GPU)
    target_link_libraries(creact_core PUBLIC SDL3::SDL3)
endif ()
