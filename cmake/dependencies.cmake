include_guard(GLOBAL)

option(CREACT_FETCH_DEPS
        "Let creact FetchContent the dependencies its enabled backends \
need (SDL3, QuickJS-NG, Yoga, stb, ThorVG, doctest) when the parent project has not \
already provided them. Turn off to be told what is missing instead of having \
it downloaded." ON)

set(CREACT_DEPS_CACHE "" CACHE PATH
        "Shared FetchContent cache directory, so several build trees reuse one \
download of SDL3/QuickJS/Yoga/stb/ThorVG instead of each fetching its own. Equivalent \
to setting FETCHCONTENT_BASE_DIR, except that only the sources are shared. \
One cache cannot serve two configures running at the same time.")

include(FetchContent)

if (CREACT_DEPS_CACHE)
    set(FETCHCONTENT_BASE_DIR "${CREACT_DEPS_CACHE}")
    message(STATUS "creact: dependency cache = ${CREACT_DEPS_CACHE}")
endif ()

function(creact_dep_dirs OUT_VAR name)
    if (CREACT_DEPS_CACHE)
        string(TOLOWER "${name}" _lower)
        set(${OUT_VAR}
                BINARY_DIR "${CMAKE_BINARY_DIR}/_deps/${_lower}-build"
                SUBBUILD_DIR "${CMAKE_BINARY_DIR}/_deps/${_lower}-subbuild"
                PARENT_SCOPE)
    else ()
        set(${OUT_VAR} "" PARENT_SCOPE)
    endif ()
endfunction()

function(_creact_refuse_fetch name what url version)
    string(TOUPPER ${name} _name_upper)
    set(_system_choice "")
    if (DEFINED CREACT_USE_SYSTEM_${_name_upper})
        set(_system_choice "  * -DCREACT_USE_SYSTEM_${_name_upper}=true  -- find_package(${name} CONFIG)\n")
    endif ()

    message(FATAL_ERROR
            "creact: needs ${what}, it does not exist yet, and CREACT_FETCH_DEPS is "
            "off so creact will not fetch it.\n"
            "Pick one, in your top-level CMakeLists.txt:\n"
            "  * -DCREACT_FETCH_DEPS=true  -- let creact FetchContent ${name} "
            "${version} (${url})\n"
            "${_system_choice}"
            "  * -DFETCHCONTENT_SOURCE_DIR_${_name_upper}=/path/to/${name}  -- build "
            "an existing local checkout, no download\n"
            "  * define ${what} yourself *before* add_subdirectory(creact); "
            "creact picks up an existing target and will not fetch a second copy.")
endfunction()

function(_creact_pin_field OUT_VAR pins name field)
    string(JSON _value ERROR_VARIABLE _error GET "${pins}" "${name}" "${field}")

    if (_error)
        set(${OUT_VAR} "" PARENT_SCOPE)
    else ()
        set(${OUT_VAR} "${_value}" PARENT_SCOPE)
    endif ()
endfunction()

function(creact_dep_pin name)
    set(_pins_file "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/dependencies.json")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_pins_file}")
    file(READ "${_pins_file}" _pins)

    _creact_pin_field(_repo "${_pins}" ${name} repo)
    _creact_pin_field(_commit "${_pins}" ${name} commit)
    _creact_pin_field(_sha256 "${_pins}" ${name} sha256)
    _creact_pin_field(_tag "${_pins}" ${name} tag)
    _creact_pin_field(_branch "${_pins}" ${name} branch)

    if (NOT _repo OR NOT _commit OR NOT _sha256)
        message(FATAL_ERROR "creact: cmake/dependencies.json has no complete pin for ${name} "
                "(repo, commit and sha256 are required).")
    endif ()

    if (_tag)
        set(_version "${_tag}")
    else ()
        set(_version "${_branch}@${_commit}")
    endif ()

    set(CREACT_DEP_VERSION "${_version}" PARENT_SCOPE)
    set(CREACT_DEP_URL "https://github.com/${_repo}/archive/${_commit}.tar.gz" PARENT_SCOPE)
    set(CREACT_DEP_SHA256 "${_sha256}" PARENT_SCOPE)
endfunction()

function(creact_grab_dep)
    cmake_parse_arguments(DEP
            ""
            "NAME;TARGET;SOURCE_SUBDIR;PRE_FETCH"
            ""
            ${ARGN}
    )

    if (NOT DEP_NAME)
        message(FATAL_ERROR "creact_grab_dep: NAME is required.")
    endif ()

    if (DEP_TARGET AND TARGET ${DEP_TARGET})
        return()
    endif ()

    string(TOUPPER ${DEP_NAME} _name_upper)
    creact_dep_pin(${DEP_NAME})

    if (CREACT_USE_SYSTEM_${_name_upper})
        find_package(${DEP_NAME} CONFIG REQUIRED)
        return()
    endif ()

    set(_source_override "${FETCHCONTENT_SOURCE_DIR_${_name_upper}}")

    if (NOT CREACT_FETCH_DEPS AND NOT _source_override)
        if (DEP_TARGET)
            set(_what "the ${DEP_TARGET} target")
        else ()
            set(_what "${DEP_NAME}")
        endif ()
        _creact_refuse_fetch(${DEP_NAME} "${_what}" "${CREACT_DEP_URL}" "${CREACT_DEP_VERSION}")
    endif ()

    if (DEP_PRE_FETCH)
        cmake_language(EVAL CODE "${DEP_PRE_FETCH}")
    endif ()

    if (_source_override)
        message(STATUS "creact: ${DEP_NAME} from ${_source_override} "
                "(FETCHCONTENT_SOURCE_DIR_${_name_upper})")
    endif ()

    creact_dep_dirs(_dep_dirs ${DEP_NAME})

    if (DEP_SOURCE_SUBDIR)
        set(_source_subdir SOURCE_SUBDIR "${DEP_SOURCE_SUBDIR}")
    else ()
        set(_source_subdir "")
    endif ()

    FetchContent_Declare(${DEP_NAME}
            URL "${CREACT_DEP_URL}"
            URL_HASH "SHA256=${CREACT_DEP_SHA256}"
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
            ${_source_subdir}
            ${_dep_dirs}
    )
    FetchContent_MakeAvailable(${DEP_NAME})
endfunction()
