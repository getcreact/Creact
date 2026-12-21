if (NOT CREACT_BACKEND_SDL3GPU OR NOT TARGET SDL3::SDL3)
    message(FATAL_ERROR "CREACT_BUILD_BENCH needs CREACT_BACKEND_SDL3GPU: the bench renders offscreen through SDL3 GPU")
endif ()

add_library(creact_bench_support STATIC
        frame_sample.cpp
        json_report.cpp
        memory_probe.cpp
        memory_table.cpp
        options.cpp
        report.cpp
        scenes.cpp
        stats.cpp
        table.cpp
)
target_include_directories(creact_bench_support PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${PROJECT_SOURCE_DIR}/runtime/src
)
target_link_libraries(creact_bench_support PUBLIC creact creact_module_browser_layout creact_module_svg_raster)
if (WIN32)
    target_link_libraries(creact_bench_support PRIVATE psapi dxgi)
endif ()

add_executable(creact_bench
        main.cpp
        offscreen_gpu.cpp
        scene_runner.cpp
)
target_link_libraries(creact_bench PRIVATE creact_bench_support creact SDL3::SDL3)

creact_stage_runtime_dlls_for(creact_bench)
creact_stage_shaders_for(creact_bench)
