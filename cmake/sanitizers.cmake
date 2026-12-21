include_guard(GLOBAL)

option(CREACT_ENABLE_SANITIZERS
        "Compile and link with AddressSanitizer and UndefinedBehaviorSanitizer (MSVC: AddressSanitizer only)"
        OFF)

function(_creact_strip_msvc_runtime_checks)
    foreach (_flags_var IN ITEMS CMAKE_C_FLAGS_DEBUG CMAKE_CXX_FLAGS_DEBUG)
        string(REGEX REPLACE "/RTC[1csu]+" "" _stripped "${${_flags_var}}")
        set(${_flags_var} "${_stripped}" PARENT_SCOPE)
    endforeach ()
endfunction()

if (CREACT_ENABLE_SANITIZERS AND MSVC)
    message(STATUS "creact: MSVC has no UBSan, so sanitizers = AddressSanitizer only")
    _creact_strip_msvc_runtime_checks()
    add_compile_options(/fsanitize=address /Zi)
    add_link_options(/DEBUG /INCREMENTAL:NO)
elseif (CREACT_ENABLE_SANITIZERS)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif ()
