include_guard(GLOBAL)

add_library(creact_diagnostics OBJECT
        src/diagnostics/boot_timing.cpp
        src/diagnostics/log.cpp
)
target_include_directories(creact_diagnostics PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
if (CREACT_BUILD_BENCH)
    target_sources(creact_diagnostics PRIVATE src/diagnostics/bench_probes.cpp)
    target_compile_definitions(creact_diagnostics PUBLIC CREACT_BENCH=1)
endif ()
