include_guard(GLOBAL)

if (CREACT_BUILD_SHARED)
    set(_creact_library_type SHARED)
    set(_creact_parts_scope PRIVATE)
else ()
    set(_creact_library_type STATIC)
    set(_creact_parts_scope PUBLIC)
endif ()

add_library(creact ${_creact_library_type}
        src/host/api_guard.cpp
        src/host/c_adapters.cpp
        src/host/c_api.cpp
        src/host/c_api_sinks.cpp
        src/host/c_clipboard_adapter.cpp
        src/host/c_conventions.cpp
        src/host/c_create.cpp
        src/host/c_http_adapter.cpp
        src/host/c_websocket_adapter.cpp
        src/host/file_watch.cpp
        src/host/handle_table.cpp
        src/host/host.cpp
        src/host/host_assets.cpp
        src/host/host_environment.cpp
        src/host/host_events.cpp
        src/host/host_factory.cpp
        src/host/host_frame.cpp
        src/host/host_impl.cpp
        src/host/host_input.cpp
        src/host/host_modules.cpp
        src/host/host_reload.cpp
        src/host/host_script.cpp
        src/host/host_sinks.cpp
        src/host/host_tick.cpp
        src/host/host_tree.cpp
        src/host/host_tree_queries.cpp
        src/host/host_tree_scroll.cpp
        src/host/host_viewport.cpp
        src/host/host_web_platform.cpp
        src/host/node_trackers.cpp
        src/host/platform_conventions.cpp
        src/host/platform_conventions_json.cpp
        src/host/platform_locale.cpp
        src/host/pushed_events.cpp
        src/modules/installed_modules.cpp
        src/modules/module.cpp
        src/modules/module_manifest.cpp
        src/modules/module_selection.cpp
)
target_link_libraries(creact
        ${_creact_parts_scope}
        creact_diagnostics
        creact_core
        creact_assets
        creact_protocol
        creact_engine
        creact_layout
        creact_render
        creact_texture_resolver
        creact_input
        creact_platform
)
if (CREACT_BACKEND_SDL3GPU)
    target_sources(creact PRIVATE src/host/host_input_sdl.cpp)
endif ()
add_library(creact::creact ALIAS creact)

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/cmake/version.h.in
        ${CMAKE_CURRENT_BINARY_DIR}/include/creact/version.h @ONLY)
target_include_directories(creact PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
)

if (CREACT_BUILD_SHARED)
    target_compile_definitions(creact PUBLIC CREACT_SHARED)
    target_link_options(creact INTERFACE ${_creact_stack_link_option})
    set_target_properties(creact PROPERTIES
            VERSION ${CREACT_VERSION}
            SOVERSION ${CREACT_VERSION_MAJOR})
endif ()
