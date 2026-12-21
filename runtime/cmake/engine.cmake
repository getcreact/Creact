include_guard(GLOBAL)

add_library(creact_engine OBJECT
        src/engine/bindings/bridge_bindings.cpp
        src/engine/bindings/clipboard_bindings.cpp
        src/engine/bindings/command_ring_bindings.cpp
        src/engine/bindings/console_bindings.cpp
        src/engine/bindings/crypto_bindings.cpp
        src/engine/bindings/engine_tree_bindings.cpp
        src/engine/bindings/http_bindings.cpp
        src/engine/bindings/input_bindings.cpp
        src/engine/bindings/net_values.cpp
        src/engine/bindings/node_geometry_bindings.cpp
        src/engine/bindings/os_random.cpp
        src/engine/bindings/storage_bindings.cpp
        src/engine/bindings/storage_writer.cpp
        src/engine/bindings/text_input_bindings.cpp
        src/engine/bindings/time_zone_hook.cpp
        src/engine/bindings/vars_bindings.cpp
        src/engine/bindings/view_bindings.cpp
        src/engine/bindings/web_bindings.cpp
        src/engine/bindings/web_socket_bindings.cpp
        src/engine/bindings/web_state.cpp
        src/engine/bundle_loading.cpp
        src/engine/bytecode_cache.cpp
        src/engine/js_exceptions.cpp
        src/engine/js_runtime.cpp
        src/engine/js_values.cpp
        src/engine/native_stack.cpp
        src/engine/scheduling/animation_frames.cpp
        src/engine/scheduling/bridge_pump.cpp
        src/engine/scheduling/microtasks.cpp
        src/engine/scheduling/promise_rejections.cpp
        src/engine/scheduling/timers.cpp
)
target_link_libraries(creact_engine PUBLIC creact_core creact_protocol creact::quickjs)
if (WIN32)
    target_link_libraries(creact_engine PUBLIC bcrypt)
endif ()
if (CREACT_BUILD_BENCH)
    target_sources(creact_engine PRIVATE src/engine/bench_js_heap.cpp)
endif ()
find_package(Threads REQUIRED)
target_link_libraries(creact_engine PUBLIC Threads::Threads)
target_include_directories(creact_engine PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/include)
set(CREACT_WINDOWS_STACK_BYTES 8388608 CACHE STRING
        "Main-thread stack reserve for Windows executables that link creact (QuickJS frames are large under MSVC)")
if (WIN32)
    math(EXPR _creact_debug_stack_bytes "${CREACT_WINDOWS_STACK_BYTES} * 4")
    set(_creact_stack_bytes "$<IF:$<CONFIG:Debug>,${_creact_debug_stack_bytes},${CREACT_WINDOWS_STACK_BYTES}>")
    if (MSVC)
        set(_creact_stack_link_option "LINKER:/STACK:${_creact_stack_bytes}")
    else ()
        set(_creact_stack_link_option "LINKER:--stack,${_creact_stack_bytes}")
    endif ()
    target_link_options(creact_engine INTERFACE ${_creact_stack_link_option})
endif ()
if (CREACT_COMMAND_RING)
    target_compile_definitions(creact_engine PRIVATE CREACT_ENABLE_COMMAND_RING=1)
else ()
    target_compile_definitions(creact_engine PRIVATE CREACT_ENABLE_COMMAND_RING=0)
endif ()
