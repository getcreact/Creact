include_guard(GLOBAL)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(_creact_package_dir ${CMAKE_INSTALL_LIBDIR}/cmake/creact)
set(CREACT_INSTALL_SHADERS_DIR ${CMAKE_INSTALL_DATADIR}/creact/shaders CACHE PATH
        "Where the installed package puts the compiled SDL3 GPU shaders, relative to the prefix")

if (APPLE)
    set_target_properties(creact PROPERTIES INSTALL_RPATH "@loader_path")
elseif (UNIX)
    set_target_properties(creact PROPERTIES INSTALL_RPATH "$ORIGIN")
endif ()

set_target_properties(creact_module_browser_layout PROPERTIES EXPORT_NAME module_browser_layout)
set_target_properties(creact_module_svg_raster PROPERTIES EXPORT_NAME module_svg_raster)

install(TARGETS creact creact_module_browser_layout creact_module_svg_raster
        EXPORT creactTargets
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(EXPORT creactTargets NAMESPACE creact:: DESTINATION ${_creact_package_dir})

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/creact DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/include/creact/version.h
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/creact)

if (CREACT_BACKEND_SDL3GPU)
    install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/shaders/ DESTINATION ${CREACT_INSTALL_SHADERS_DIR})
endif ()

configure_package_config_file(${CMAKE_CURRENT_SOURCE_DIR}/cmake/creactConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/creactConfig.cmake
        INSTALL_DESTINATION ${_creact_package_dir}
        PATH_VARS CREACT_INSTALL_SHADERS_DIR
)
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/creactConfigVersion.cmake
        VERSION ${CREACT_VERSION}
        COMPATIBILITY SameMajorVersion
)
install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/creactConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/creactConfigVersion.cmake
        DESTINATION ${_creact_package_dir}
)
