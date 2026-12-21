if (CMAKE_SYSTEM_NAME STREQUAL "NintendoSwitch")
    set(_creact_qjs_no_system_libs_default ON)
else ()
    set(_creact_qjs_no_system_libs_default OFF)
endif ()

option(CREACT_QUICKJS_NO_SYSTEM_LIBS
        "Drop QuickJS's system library links (toolchains where libm/pthread live in libc)"
        ${_creact_qjs_no_system_libs_default})

function(_creact_quiet_quickjs_warnings)
    foreach (_qjs_target qjs qjsc qjs_exe run-test262)
        if (TARGET ${_qjs_target} AND NOT MSVC)
            target_compile_options(${_qjs_target} PRIVATE
                    $<$<C_COMPILER_ID:GNU>:-Wno-unterminated-string-initialization>
                    $<$<OR:$<C_COMPILER_ID:Clang>,$<C_COMPILER_ID:AppleClang>>:-Wno-unknown-warning-option>
                    $<$<OR:$<C_COMPILER_ID:Clang>,$<C_COMPILER_ID:AppleClang>>:-Wno-unterminated-string-initialization>
                    $<$<OR:$<C_COMPILER_ID:Clang>,$<C_COMPILER_ID:AppleClang>>:-Wno-incompatible-pointer-types-discards-qualifiers>
                    $<$<OR:$<C_COMPILER_ID:Clang>,$<C_COMPILER_ID:AppleClang>>:-Wno-error=nan-infinity-disabled>
                    $<$<OR:$<C_COMPILER_ID:Clang>,$<C_COMPILER_ID:AppleClang>>:-Wno-nan-infinity-disabled>
                    -fno-fast-math
                    -fno-finite-math-only
            )
        endif ()
    endforeach ()
endfunction()

function(_creact_trim_quickjs_tools)
    foreach (_qjs_extra qjs-libc qjs_exe qjsc api-test lre-test run-test262 function_source)
        if (TARGET ${_qjs_extra})
            set_target_properties(${_qjs_extra} PROPERTIES EXCLUDE_FROM_ALL TRUE)
        endif ()
    endforeach ()
endfunction()

function(_creact_drop_quickjs_system_libs)
    get_target_property(_qjs_alias qjs ALIASED_TARGET)
    if (NOT _qjs_alias)
        set_property(TARGET qjs PROPERTY INTERFACE_LINK_LIBRARIES "")
        set_property(TARGET qjs PROPERTY LINK_LIBRARIES "")
    endif ()
endfunction()

option(CREACT_QUICKJS_OPTIMIZE_DEBUG
        "Build QuickJS optimized in MSVC Debug configurations too: unoptimized interpreter frames are so large that ordinary JS recursion overflows the stack, and the interpreter is several times slower" ON)

macro(_creact_optimize_quickjs_debug)
    if (MSVC AND CREACT_QUICKJS_OPTIMIZE_DEBUG)
        foreach (_qjs_lang C CXX)
            string(REGEX REPLACE "/RTC[1csu]+" "" CMAKE_${_qjs_lang}_FLAGS_DEBUG "${CMAKE_${_qjs_lang}_FLAGS_DEBUG}")
            string(REPLACE "/Od" "/O2" CMAKE_${_qjs_lang}_FLAGS_DEBUG "${CMAKE_${_qjs_lang}_FLAGS_DEBUG}")
            string(REPLACE "/Ob0" "/Ob2" CMAKE_${_qjs_lang}_FLAGS_DEBUG "${CMAKE_${_qjs_lang}_FLAGS_DEBUG}")
        endforeach ()
    endif ()
endmacro()

function(creact_provide_quickjs)
    _creact_optimize_quickjs_debug()
    creact_grab_dep(
            NAME quickjs_ng
            TARGET qjs
    )

    if (NOT TARGET qjs)
        message(FATAL_ERROR
                "creact: QuickJS-NG is present but defines no `qjs` target. Provide it "
                "under that name, or point FETCHCONTENT_SOURCE_DIR_QUICKJS_NG at a "
                "QuickJS-NG checkout.")
    endif ()

    _creact_quiet_quickjs_warnings()

    get_target_property(_qjs_imported qjs IMPORTED)
    if (NOT _qjs_imported AND NOT FETCHCONTENT_SOURCE_DIR_QUICKJS_NG)
        get_target_property(_qjs_source_dir qjs SOURCE_DIR)
        include(${CMAKE_CURRENT_LIST_DIR}/../cmake/quickjs_patch.cmake)
        creact_patch_quickjs("${_qjs_source_dir}")
    else ()
        message(WARNING "creact: QuickJS comes from outside creact's own fetch and is not patched; Windows dates "
                "keep today's DST offset and creact_host_set_time_zone_offset has no effect")
    endif ()

    if (CMAKE_SYSTEM_NAME MATCHES "^(NintendoSwitch|iOS)$")
        _creact_trim_quickjs_tools()
    endif ()

    if (CREACT_QUICKJS_NO_SYSTEM_LIBS)
        _creact_drop_quickjs_system_libs()
    endif ()

    if (NOT TARGET creact::quickjs)
        add_library(creact::quickjs ALIAS qjs)
    endif ()
endfunction()

function(creact_provide_yoga)
    creact_grab_dep(
            NAME yoga
            TARGET yogacore
            SOURCE_SUBDIR yoga
    )

    if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(yogacore PRIVATE
                -Wno-unknown-warning-option
                -Wno-error=macro-redefined
                -Wno-error=nan-infinity-disabled
                -Wno-nan-infinity-disabled)
    endif ()

    if (NOT MSVC)
        target_compile_options(yogacore PRIVATE -fno-fast-math -fno-finite-math-only)
    endif ()

    if (NOT TARGET creact::yoga)
        add_library(creact::yoga ALIAS yogacore)
    endif ()
endfunction()

function(creact_provide_stb)
    if (TARGET creact_stb)
        return()
    endif ()

    creact_grab_dep(
            NAME stb
    )
    FetchContent_GetProperties(stb)

    add_library(creact_stb INTERFACE)
    target_include_directories(creact_stb SYSTEM INTERFACE "${stb_SOURCE_DIR}")
    add_library(creact::stb ALIAS creact_stb)
endfunction()

function(creact_provide_glad)
    if (NOT CREACT_BACKEND_OPENGL OR NOT CREACT_GLAD_VENDORED OR TARGET creact_glad)
        return()
    endif ()

    add_library(creact_glad STATIC ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/glad/src/glad.c)
    target_include_directories(creact_glad PUBLIC ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/glad/include)
    set_target_properties(creact_glad PROPERTIES
            C_STANDARD 11
            POSITION_INDEPENDENT_CODE ON)
endfunction()

function(_creact_strip_thorvg_allocators tvg_src config_dir)
    file(READ "${tvg_src}/renderer/tvgInitializer.cpp" _initializer)
    string(FIND "${_initializer}" "void* operator new(std::size_t size)" _operators_at)
    if (_operators_at EQUAL -1)
        message(FATAL_ERROR
                "creact: ThorVG's tvgInitializer.cpp no longer defines the global operator new/delete "
                "creact strips from it. Check the pinned ThorVG before building.")
    endif ()
    string(SUBSTRING "${_initializer}" 0 ${_operators_at} _initializer)
    file(WRITE "${config_dir}/tvgInitializer.cpp.in" "${_initializer}")
    configure_file("${config_dir}/tvgInitializer.cpp.in" "${config_dir}/tvgInitializer.cpp" COPYONLY)
endfunction()

function(_creact_write_thorvg_config config_dir)
    creact_dep_pin(thorvg)
    string(REGEX REPLACE "^v" "" _version "${CREACT_DEP_VERSION}")
    file(WRITE "${config_dir}/config.h.in"
            "#define THORVG_VERSION_STRING \"${_version}\"\n"
            "#define THORVG_CPU_ENGINE_SUPPORT 1\n"
            "#define THORVG_SVG_LOADER_SUPPORT 1\n")
    configure_file("${config_dir}/config.h.in" "${config_dir}/config.h" COPYONLY)
endfunction()

function(creact_provide_thorvg)
    if (NOT CREACT_SVG)
        return()
    endif ()

    if (TARGET creact_thorvg)
        if (NOT TARGET creact::thorvg)
            add_library(creact::thorvg ALIAS creact_thorvg)
        endif ()

        return()
    endif ()

    creact_grab_dep(
            NAME thorvg
    )
    FetchContent_GetProperties(thorvg)

    set(_tvg "${thorvg_SOURCE_DIR}/src")
    set(_tvg_config_dir "${CMAKE_CURRENT_BINARY_DIR}/thorvg_config")
    _creact_strip_thorvg_allocators("${_tvg}" "${_tvg_config_dir}")
    _creact_write_thorvg_config("${_tvg_config_dir}")

    add_library(creact_thorvg STATIC
            ${_tvg}/common/tvgCompressor.cpp
            ${_tvg}/common/tvgMath.cpp
            ${_tvg}/common/tvgStr.cpp
            ${_tvg}/renderer/tvgAccessor.cpp
            ${_tvg}/renderer/tvgAnimation.cpp
            ${_tvg}/renderer/tvgCanvas.cpp
            ${_tvg}/renderer/tvgFill.cpp
            ${_tvg_config_dir}/tvgInitializer.cpp
            ${_tvg}/renderer/tvgLoaderMgr.cpp
            ${_tvg}/renderer/tvgPaint.cpp
            ${_tvg}/renderer/tvgPicture.cpp
            ${_tvg}/renderer/tvgRender.cpp
            ${_tvg}/renderer/tvgSaver.cpp
            ${_tvg}/renderer/tvgScene.cpp
            ${_tvg}/renderer/tvgShape.cpp
            ${_tvg}/renderer/tvgTaskScheduler.cpp
            ${_tvg}/renderer/tvgText.cpp
            ${_tvg}/renderer/cpu_engine/tvgSwBlendOp.cpp
            ${_tvg}/renderer/cpu_engine/tvgSwFill.cpp
            ${_tvg}/renderer/cpu_engine/tvgSwImage.cpp
            ${_tvg}/renderer/cpu_engine/tvgSwMemPool.cpp
            ${_tvg}/renderer/cpu_engine/tvgSwPostEffect.cpp
            ${_tvg}/renderer/cpu_engine/tvgSwRaster.cpp
            ${_tvg}/renderer/cpu_engine/tvgSwRenderer.cpp
            ${_tvg}/renderer/cpu_engine/tvgSwRle.cpp
            ${_tvg}/renderer/cpu_engine/tvgSwShape.cpp
            ${_tvg}/renderer/cpu_engine/tvgSwStroke.cpp
            ${_tvg}/renderer/cpu_engine/tvgSwUtil.cpp
            ${_tvg}/loaders/raw/tvgRawLoader.cpp
            ${_tvg}/loaders/svg/tvgSvgBuilder.cpp
            ${_tvg}/loaders/svg/tvgSvgCssStyle.cpp
            ${_tvg}/loaders/svg/tvgSvgLoader.cpp
            ${_tvg}/loaders/svg/tvgSvgPath.cpp
            ${_tvg}/loaders/svg/tvgSvgUtil.cpp
            ${_tvg}/loaders/svg/tvgXmlParser.cpp
    )

    target_include_directories(creact_thorvg SYSTEM PUBLIC "${thorvg_SOURCE_DIR}/inc")
    target_include_directories(creact_thorvg PRIVATE
            "${_tvg_config_dir}"
            "${_tvg}/common"
            "${_tvg}/renderer"
            "${_tvg}/renderer/cpu_engine"
            "${_tvg}/loaders/raw"
            "${_tvg}/loaders/svg")
    target_compile_definitions(creact_thorvg PUBLIC TVG_STATIC)
    if (WIN32)
        target_compile_definitions(creact_thorvg PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    endif ()
    target_compile_features(creact_thorvg PRIVATE cxx_std_14)
    set_target_properties(creact_thorvg PROPERTIES POSITION_INDEPENDENT_CODE ON)
    if (MSVC)
        target_compile_options(creact_thorvg PRIVATE /w)
    else ()
        target_compile_options(creact_thorvg PRIVATE -w -fno-fast-math -fno-finite-math-only)
    endif ()

    add_library(creact::thorvg ALIAS creact_thorvg)
endfunction()

creact_provide_quickjs()
creact_provide_yoga()
creact_provide_stb()
creact_provide_glad()
creact_provide_thorvg()
