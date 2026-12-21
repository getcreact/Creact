include_guard(GLOBAL)

set(_creact_platform_sources "")
if (TARGET SDL3::SDL3)
    list(APPEND _creact_platform_sources
            src/platform/sdl_cursor.cpp
            src/platform/sdl_device_events.cpp
            src/platform/sdl_event_shim.cpp
            src/platform/sdl_key_events.cpp
            src/platform/sdl_log_sink.cpp
            src/platform/sdl_pointer_events.cpp
    )
endif ()
if (ANDROID)
    list(APPEND _creact_platform_sources src/platform/android_asset_source.cpp)
endif ()

if (_creact_platform_sources)
    add_library(creact_platform OBJECT ${_creact_platform_sources})
    target_link_libraries(creact_platform PUBLIC creact_core)
    if (TARGET SDL3::SDL3)
        target_link_libraries(creact_platform PUBLIC SDL3::SDL3)
    endif ()
else ()
    add_library(creact_platform INTERFACE)
    target_link_libraries(creact_platform INTERFACE creact_core)
endif ()
