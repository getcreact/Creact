include_guard(GLOBAL)

set(_creact_first_party_targets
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
        creact
        creact_module_browser_layout
        creact_module_svg_raster
        creact_module_browser_layout_objects
        creact_module_svg_raster_objects
)

set(_creact_finite_math_targets
        creact_core
        creact_layout
        creact_render
        creact
)

set(_creact_private_definitions CREACT_BUILDING)
if (CREACT_BUILD_SHARED)
    list(APPEND _creact_private_definitions CREACT_SHARED)
endif ()
if (MSVC)
    set(_creact_warning_flags /W3)
    list(APPEND _creact_private_definitions _CRT_SECURE_NO_WARNINGS)
else ()
    set(_creact_warning_flags
            -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
endif ()

foreach (_creact_target IN LISTS _creact_first_party_targets)
    if (NOT TARGET ${_creact_target})
        continue()
    endif ()
    get_target_property(_creact_target_type ${_creact_target} TYPE)
    if (_creact_target_type STREQUAL "INTERFACE_LIBRARY")
        target_compile_features(${_creact_target} INTERFACE cxx_std_20)
    else ()
        target_compile_features(${_creact_target} PUBLIC cxx_std_20)
        target_compile_options(${_creact_target} PRIVATE ${_creact_warning_flags})
        target_compile_definitions(${_creact_target} PRIVATE ${_creact_private_definitions})
    endif ()
endforeach ()

if (NOT MSVC)
    foreach (_creact_finite_target IN LISTS _creact_finite_math_targets)
        if (TARGET ${_creact_finite_target})
            target_compile_options(${_creact_finite_target} PRIVATE
                    -fno-fast-math -fno-finite-math-only)
        endif ()
    endforeach ()
endif ()
