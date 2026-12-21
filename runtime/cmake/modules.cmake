include_guard(GLOBAL)

function(_creact_add_module name)
    if (CREACT_BUILD_SHARED)
        add_library(${name}_objects OBJECT ${ARGN})
        target_link_libraries(${name}_objects PRIVATE creact_core creact_layout creact_render)
        target_link_libraries(creact PRIVATE ${name}_objects)
        add_library(${name} INTERFACE)
        target_link_libraries(${name} INTERFACE creact)
    else ()
        add_library(${name} STATIC ${ARGN})
        target_link_libraries(${name} PUBLIC creact)
    endif ()
endfunction()

function(_creact_module_sources_target name OUT_VAR)
    if (CREACT_BUILD_SHARED)
        set(${OUT_VAR} ${name}_objects PARENT_SCOPE)
    else ()
        set(${OUT_VAR} ${name} PARENT_SCOPE)
    endif ()
endfunction()

_creact_add_module(creact_module_browser_layout src/modules/browser_layout/browser_layout.cpp)
add_library(creact::module_browser_layout ALIAS creact_module_browser_layout)

_creact_add_module(creact_module_svg_raster
        src/modules/svg_raster/svg_raster.cpp
        src/modules/svg_raster/thorvg_rasterizer.cpp
)
_creact_module_sources_target(creact_module_svg_raster _creact_svg_raster_sources)
if (CREACT_SVG)
    target_link_libraries(${_creact_svg_raster_sources} PRIVATE creact::thorvg)
    target_compile_definitions(${_creact_svg_raster_sources} PRIVATE CREACT_ENABLE_SVG=1)
else ()
    target_compile_definitions(${_creact_svg_raster_sources} PRIVATE CREACT_ENABLE_SVG=0)
endif ()
add_library(creact::module_svg_raster ALIAS creact_module_svg_raster)
