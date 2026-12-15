cmake_minimum_required(VERSION 3.14...4.0)

if (CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    if (CMAKE_SYSTEM_NAME STREQUAL "Windows" OR CMAKE_SYSTEM_NAME STREQUAL "DOS")
        set(CMAKE_OSX_ARCHITECTURES "")
    endif ()
    if (CMAKE_SYSTEM_NAME STREQUAL "Windows")
        # Skip linking in compiler tests to prevent LNK1181 arm64.obj cross-compilation errors on macOS
        set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
    endif ()
endif ()

project(c_str_span VERSION 0.0.4 LANGUAGES C)

if (NOT DEFINED c_str_span_IS_TOP_LEVEL)
    string(COMPARE EQUAL "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}" c_str_span_IS_TOP_LEVEL)
endif ()

if (NOT c_str_span_IS_TOP_LEVEL)
    # Prevent parent coverage instrumentation from leaking into subproject builds
    foreach (_flag_var IN ITEMS
            CMAKE_C_FLAGS CMAKE_C_FLAGS_DEBUG CMAKE_C_FLAGS_RELEASE
            CMAKE_C_FLAGS_RELWITHDEBINFO CMAKE_C_FLAGS_MINSIZEREL
            CMAKE_SHARED_LINKER_FLAGS CMAKE_SHARED_LINKER_FLAGS_DEBUG)
        if (DEFINED ${_flag_var})
            string(REGEX REPLACE "(--coverage|-fprofile-arcs|-ftest-coverage)" "" ${_flag_var} "${${_flag_var}}")
        endif ()
    endforeach ()
    unset(_flag_var)
endif ()

if (CMAKE_SYSTEM_NAME STREQUAL "DOS" AND NOT DEFINED CMAKE_INSTALL_LIBDIR)
    set(CMAKE_INSTALL_LIBDIR "lib" CACHE PATH "Object code libraries")
endif ()
include(GNUInstallDirs)

#===========#
# Options   #
#===========#

function(_c_str_span_cache_str name doc)
    set("C_STR_SPAN_${name}" "" CACHE STRING "${doc}")
    if (DEFINED "CDD_${name}" AND NOT "${CDD_${name}}" STREQUAL "")
        set("C_STR_SPAN_${name}" "${CDD_${name}}" CACHE STRING "${doc}" FORCE)
    endif ()
endfunction()

function(_c_str_span_declare_options)
    set(_default_testing "${c_str_span_IS_TOP_LEVEL}")
    foreach (_alias IN ITEMS
            C_STR_SPAN_TESTING BUILD_TESTING_C_STR_SPAN
            c_str_span_TESTING BUILD_TESTING_c_str_span)
        if (DEFINED ${_alias})
            set(_default_testing "${${_alias}}")
        endif ()
    endforeach ()

    option(C_STR_SPAN_BUILD_TESTING "Build c_str_span tests" "${_default_testing}")
    option(C_STR_SPAN_INSTALL "Generate install and packaging targets for c_str_span" "${c_str_span_IS_TOP_LEVEL}")
    option(C_STR_SPAN_BUILD_AMALGAMATION "Generate header-only amalgamation (STB-style)" OFF)
    option(PRECONDITIONS "Enable precondition checking" ON)
    option(C_STR_SPAN_COVERAGE "Enable code coverage" OFF)
    option(CODE_COVERAGE "Enable code coverage" OFF)
    option(C_STR_SPAN_LTO "Enable Link-Time Optimization (LTO)" OFF)

    _c_str_span_cache_str(CRT_LINKAGE "MSVC CRT Linkage: Static, Shared, or empty for default")
    _c_str_span_cache_str(MSVC_RTC    "MSVC Runtime Checks: RTC1, RTCs, RTCu, RTCsu, RTCus, OFF, or empty")
    _c_str_span_cache_str(CHARSET     "Character set: UNICODE, ANSI, or empty for default")
    _c_str_span_cache_str(THREADING   "Threading mode: ON/Multi, OFF/Single, or empty for default")
    _c_str_span_cache_str(DEPS        "Dependency resolution strategy")

    # Consume monorepo CI FetchContent overrides to prevent unused-CLI warnings
    foreach (_fc_var IN ITEMS
            FETCHCONTENT_SOURCE_DIR_AUTO-WIN-MSVC
            FETCHCONTENT_SOURCE_DIR_AUTO_WIN_MSVC
            FETCHCONTENT_SOURCE_DIR_C-ABSTRACT-HTTP
            FETCHCONTENT_SOURCE_DIR_C_ABSTRACT_HTTP
            FETCHCONTENT_SOURCE_DIR_C-ORM
            FETCHCONTENT_SOURCE_DIR_C_ORM
            FETCHCONTENT_SOURCE_DIR_C-STR-SPAN
            FETCHCONTENT_SOURCE_DIR_C_STR_SPAN
            FETCHCONTENT_SOURCE_DIR_C89STRINGUTILS
            FETCHCONTENT_SOURCE_DIR_CDD-C
            FETCHCONTENT_SOURCE_DIR_CDD_C
            FETCHCONTENT_SOURCE_DIR_CFS
            FETCHCONTENT_SOURCE_DIR_C_FS
            FETCHCONTENT_SOURCE_DIR_PARSON)
        if (DEFINED ${_fc_var})
            set(_unused "${${_fc_var}}")
        endif ()
    endforeach ()
endfunction()
_c_str_span_declare_options()

#=================#
# Build interface #
#=================#

function(_c_str_span_setup_compiler_flags)
    add_library(c_str_span_compiler_flags INTERFACE)

    if (CMAKE_SYSTEM_NAME STREQUAL "DOS" AND CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
        get_filename_component(_cc_name "${CMAKE_C_COMPILER}" NAME)
        if (_cc_name MATCHES [[^wcl(\.exe)?$]])
            if (NOT CMAKE_C_FLAGS MATCHES "(^| )-m[smlchf]( |$)")
                target_compile_options(c_str_span_compiler_flags INTERFACE -mm -zm -zc -zt=128)
            endif ()
            if (NOT CMAKE_EXE_LINKER_FLAGS MATCHES "stack=")
                if (COMMAND target_link_options)
                    target_link_options(c_str_span_compiler_flags INTERFACE "SHELL:option stack=16384")
                else ()
                    set_property(TARGET c_str_span_compiler_flags APPEND_STRING
                        PROPERTY INTERFACE_C_STR_SPAN_LINK_FLAGS " option stack=16384")
                endif ()
            endif ()
        endif ()
    endif ()

    if (MSVC)
        set(_cmp0091 "")
        if (POLICY CMP0091)
            cmake_policy(GET CMP0091 _cmp0091)
        endif ()
        set(_cmp0092 "")
        if (POLICY CMP0092)
            cmake_policy(GET CMP0092 _cmp0092)
        endif ()
        set(_cmp0184 "")
        if (POLICY CMP0184)
            cmake_policy(GET CMP0184 _cmp0184)
        endif ()

        if (NOT _cmp0092 STREQUAL "NEW" AND CMAKE_C_FLAGS MATCHES "[/-]W[0-4]")
            string(REGEX REPLACE "[/-]W[0-4]" "" CMAKE_C_FLAGS "${CMAKE_C_FLAGS}")
            set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS}" PARENT_SCOPE)
        endif ()

        target_compile_options(c_str_span_compiler_flags INTERFACE -W4 -WX)
        if (NOT DEFINED MSVC_VERSION OR MSVC_VERSION GREATER_EQUAL 1910)
            target_compile_options(c_str_span_compiler_flags INTERFACE -permissive-)
        endif ()
        if (NOT CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
            if (COMMAND target_link_options)
                target_link_options(c_str_span_compiler_flags INTERFACE "/MANIFEST:NO")
            else ()
                set_property(TARGET c_str_span_compiler_flags APPEND_STRING
                    PROPERTY INTERFACE_C_STR_SPAN_LINK_FLAGS " /MANIFEST:NO")
            endif ()
        endif ()

        string(TOUPPER "${C_STR_SPAN_CRT_LINKAGE}" _crt)
        set(_msvc_rt "")
        set(_rt_flag_base "")
        if (_crt MATCHES "^(STATIC|[/-]?MTD?)$")
            set(_msvc_rt "MultiThreaded$<$<CONFIG:Debug>:Debug>")
            set(_rt_flag_base "-MT")
        elseif (_crt MATCHES "^(SHARED|DYNAMIC|[/-]?MDD?)$")
            set(_msvc_rt "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
            set(_rt_flag_base "-MD")
        elseif (NOT DEFINED CMAKE_MSVC_RUNTIME_LIBRARY OR CMAKE_MSVC_RUNTIME_LIBRARY STREQUAL "")
            if ((DEFINED VCPKG_CRT_LINKAGE AND VCPKG_CRT_LINKAGE STREQUAL "static")
                    OR (DEFINED VCPKG_TARGET_TRIPLET AND VCPKG_TARGET_TRIPLET MATCHES "-static$" AND NOT DEFINED VCPKG_CRT_LINKAGE))
                set(_msvc_rt "MultiThreaded$<$<CONFIG:Debug>:Debug>")
                set(_rt_flag_base "-MT")
            endif ()
        endif ()

        if (_msvc_rt)
            if (_cmp0091 STREQUAL "NEW")
                set_property(TARGET c_str_span_compiler_flags
                    PROPERTY INTERFACE_C_STR_SPAN_MSVC_RT "${_msvc_rt}")
            else ()
                foreach (_var IN ITEMS
                        CMAKE_C_FLAGS CMAKE_C_FLAGS_DEBUG CMAKE_C_FLAGS_RELEASE
                        CMAKE_C_FLAGS_MINSIZEREL CMAKE_C_FLAGS_RELWITHDEBINFO)
                    if (DEFINED ${_var})
                        string(REGEX REPLACE "[/-]M[TD]d?" "" ${_var} "${${_var}}")
                        set(${_var} "${${_var}}" PARENT_SCOPE)
                    endif ()
                endforeach ()
                target_compile_options(c_str_span_compiler_flags INTERFACE
                    "$<$<CONFIG:Debug>:${_rt_flag_base}d>"
                    "$<$<NOT:$<CONFIG:Debug>>:${_rt_flag_base}>"
                )
            endif ()
        endif ()

        string(REGEX REPLACE "^[/-]" "" _rtc_clean "${C_STR_SPAN_MSVC_RTC}")
        string(TOUPPER "${_rtc_clean}" _rtc)
        if (_rtc STREQUAL "OFF" OR _rtc STREQUAL "NONE" OR _rtc_clean MATCHES "^RTC(1|s|u|su|us)$")
            if (_cmp0184 STREQUAL "NEW")
                set(_rtc_prop "")
                if (_rtc_clean MATCHES "^RTC(1|su|us)$")
                    set(_rtc_prop "$<$<CONFIG:Debug>:StackFrameErrorCheck;UninitializedVariable>")
                elseif (_rtc_clean STREQUAL "RTCs")
                    set(_rtc_prop "$<$<CONFIG:Debug>:StackFrameErrorCheck>")
                elseif (_rtc_clean STREQUAL "RTCu")
                    set(_rtc_prop "$<$<CONFIG:Debug>:UninitializedVariable>")
                endif ()
                set_property(TARGET c_str_span_compiler_flags
                    PROPERTY INTERFACE_C_STR_SPAN_MSVC_RTC_SET TRUE)
                set_property(TARGET c_str_span_compiler_flags
                    PROPERTY INTERFACE_C_STR_SPAN_MSVC_RTC "${_rtc_prop}")
            else ()
                foreach (_var IN ITEMS
                        CMAKE_C_FLAGS CMAKE_C_FLAGS_DEBUG CMAKE_C_FLAGS_RELEASE
                        CMAKE_C_FLAGS_MINSIZEREL CMAKE_C_FLAGS_RELWITHDEBINFO)
                    if (DEFINED ${_var})
                        string(REGEX REPLACE "[/-]RTC[1su]+" "" ${_var} "${${_var}}")
                        set(${_var} "${${_var}}" PARENT_SCOPE)
                    endif ()
                endforeach ()
                if (_rtc_clean MATCHES "^RTC(1|s|u|su|us)$")
                    target_compile_options(c_str_span_compiler_flags INTERFACE
                        "$<$<CONFIG:Debug>:/${_rtc_clean}>")
                endif ()
            endif ()
        endif ()
    elseif (CMAKE_C_COMPILER_ID MATCHES "^(GNU|LCC|Clang|AppleClang|ARMClang)$")
        target_compile_options(c_str_span_compiler_flags INTERFACE
            -Werror -Wall -Wextra -Wpedantic -Wshadow -Wformat=2
            -Wconversion -Wsign-conversion -Wcast-align
            -Wundef -Wpointer-arith -Wcast-qual -Wwrite-strings
            "$<$<COMPILE_LANGUAGE:C>:-Wstrict-prototypes;-Wold-style-definition;-Wmissing-prototypes;-Wmissing-declarations;-Wdeclaration-after-statement>"
        )
        if (CMAKE_C_COMPILER_ID MATCHES "Clang")
            target_compile_options(c_str_span_compiler_flags INTERFACE -Wshorten-64-to-32)
        endif ()

        if (C_STR_SPAN_COVERAGE OR CODE_COVERAGE)
            target_compile_definitions(c_str_span_compiler_flags INTERFACE
                "$<$<CONFIG:Debug>:DEBUG=1>"
            )
            if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
                target_compile_options(c_str_span_compiler_flags INTERFACE
                    "$<$<CONFIG:Debug>:-U_FORTIFY_SOURCE>"
                    "$<$<CONFIG:Debug>:-D_FORTIFY_SOURCE=0>"
                    "$<$<CONFIG:Debug>:-fno-builtin>"
                )
            endif ()
            target_compile_options(c_str_span_compiler_flags INTERFACE
                "$<$<CONFIG:Debug>:-fprofile-arcs>"
                "$<$<CONFIG:Debug>:-ftest-coverage>"
            )
            if (COMMAND target_link_options)
                target_link_options(c_str_span_compiler_flags INTERFACE "$<$<CONFIG:Debug>:--coverage>")
            else ()
                target_link_libraries(c_str_span_compiler_flags INTERFACE "$<$<CONFIG:Debug>:--coverage>")
            endif ()
        endif ()
    endif ()

    if (MINGW)
        target_compile_definitions(c_str_span_compiler_flags INTERFACE __USE_MINGW_ANSI_STDIO=1)
    endif ()

    string(TOUPPER "${C_STR_SPAN_CHARSET}" _charset)
    if (_charset STREQUAL "UNICODE")
        target_compile_definitions(c_str_span_compiler_flags INTERFACE UNICODE _UNICODE)
    elseif ((_charset STREQUAL "ANSI" OR _charset STREQUAL "MBCS") AND (WIN32 OR MSVC))
        target_compile_definitions(c_str_span_compiler_flags INTERFACE _MBCS)
    endif ()

    string(TOUPPER "${C_STR_SPAN_THREADING}" _threading)
    if (_threading MATCHES "^(ON|TRUE|1|MULTI|MULTI[-_]?THREADED)$")
        target_compile_definitions(c_str_span_compiler_flags INTERFACE C_STR_SPAN_MULTI_THREADED=1)
    elseif (_threading MATCHES "^(OFF|FALSE|0|SINGLE|SINGLE[-_]?THREADED)$")
        target_compile_definitions(c_str_span_compiler_flags INTERFACE C_STR_SPAN_SINGLE_THREADED=1 GREATEST_SINGLE_THREADED=1)
    endif ()

    if (NOT WIN32 AND NOT MSVC AND NOT CMAKE_SYSTEM_NAME STREQUAL "DOS")
        find_library(_c_str_span_libm m)
        mark_as_advanced(_c_str_span_libm)
        if (_c_str_span_libm)
            target_link_libraries(c_str_span_compiler_flags INTERFACE m)
            set_property(TARGET c_str_span_compiler_flags PROPERTY INTERFACE_C_STR_SPAN_NEED_LIBM TRUE)
        endif ()
    endif ()

    if (CMAKE_INTERPROCEDURAL_OPTIMIZATION OR C_STR_SPAN_LTO)
        set(_use_lld FALSE)
        if (CMAKE_C_COMPILER_ID STREQUAL "Clang" AND NOT APPLE AND NOT MSVC AND NOT WIN32)
            find_program(_c_str_span_lld NAMES ld.lld lld)
            mark_as_advanced(_c_str_span_lld)
            if (_c_str_span_lld)
                set(_use_lld TRUE)
                string(APPEND CMAKE_EXE_LINKER_FLAGS " -fuse-ld=lld")
                string(APPEND CMAKE_SHARED_LINKER_FLAGS " -fuse-ld=lld")
            endif ()
        endif ()
        include(CheckIPOSupported)
        check_ipo_supported(RESULT _ipo_ok LANGUAGES C)
        if (_ipo_ok)
            set_property(TARGET c_str_span_compiler_flags PROPERTY INTERFACE_C_STR_SPAN_IPO TRUE)
            if (_use_lld)
                if (COMMAND target_link_options)
                    target_link_options(c_str_span_compiler_flags INTERFACE "-fuse-ld=lld")
                else ()
                    set_property(TARGET c_str_span_compiler_flags APPEND_STRING
                        PROPERTY INTERFACE_C_STR_SPAN_LINK_FLAGS " -fuse-ld=lld")
                endif ()
            endif ()
        endif ()
    endif ()
endfunction()
_c_str_span_setup_compiler_flags()

function(c_str_span_configure_target target_name)
    target_link_libraries("${target_name}" PRIVATE "$<BUILD_INTERFACE:c_str_span_compiler_flags>")

    set_target_properties("${target_name}" PROPERTIES
        C_STANDARD 90
        C_VISIBILITY_PRESET hidden
    )
    if (NOT CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
        set_property(TARGET "${target_name}" PROPERTY C_EXTENSIONS OFF)
        if (NOT DEFINED MSVC_VERSION OR MSVC_VERSION GREATER 1900)
            set_property(TARGET "${target_name}" PROPERTY C_STANDARD_REQUIRED ON)
        endif ()
    endif ()

    get_target_property(_msvc_rt c_str_span_compiler_flags INTERFACE_C_STR_SPAN_MSVC_RT)
    if (_msvc_rt)
        set_property(TARGET "${target_name}" PROPERTY MSVC_RUNTIME_LIBRARY "${_msvc_rt}")
    endif ()

    get_target_property(_msvc_rtc_set c_str_span_compiler_flags INTERFACE_C_STR_SPAN_MSVC_RTC_SET)
    if (_msvc_rtc_set)
        get_target_property(_msvc_rtc c_str_span_compiler_flags INTERFACE_C_STR_SPAN_MSVC_RTC)
        if (NOT _msvc_rtc)
            set(_msvc_rtc "")
        endif ()
        set_property(TARGET "${target_name}" PROPERTY MSVC_RUNTIME_CHECKS "${_msvc_rtc}")
    endif ()

    get_target_property(_ipo c_str_span_compiler_flags INTERFACE_C_STR_SPAN_IPO)
    if (_ipo)
        set_property(TARGET "${target_name}" PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
    endif ()

    get_target_property(_type "${target_name}" TYPE)
    get_target_property(_link_flags c_str_span_compiler_flags INTERFACE_C_STR_SPAN_LINK_FLAGS)
    if (_link_flags AND _type MATCHES "^(EXECUTABLE|SHARED_LIBRARY|MODULE_LIBRARY)$")
        set_property(TARGET "${target_name}" APPEND_STRING PROPERTY LINK_FLAGS "${_link_flags}")
    endif ()

    get_target_property(_need_libm c_str_span_compiler_flags INTERFACE_C_STR_SPAN_NEED_LIBM)
    if (_need_libm AND _type STREQUAL "STATIC_LIBRARY")
        target_link_libraries("${target_name}" PRIVATE m)
    endif ()

    if (c_str_span_IS_TOP_LEVEL)
        if (WIN32 OR CYGWIN OR MSYS)
            set(_lib_dir "${PROJECT_BINARY_DIR}")
            set(_bin_dir "${PROJECT_BINARY_DIR}")
        else ()
            set(_lib_dir "${PROJECT_BINARY_DIR}/lib")
            set(_bin_dir "${PROJECT_BINARY_DIR}/bin")
        endif ()
        if (NOT DEFINED CMAKE_ARCHIVE_OUTPUT_DIRECTORY)
            set_property(TARGET "${target_name}" PROPERTY ARCHIVE_OUTPUT_DIRECTORY "${_lib_dir}")
        endif ()
        if (NOT DEFINED CMAKE_LIBRARY_OUTPUT_DIRECTORY)
            set_property(TARGET "${target_name}" PROPERTY LIBRARY_OUTPUT_DIRECTORY "${_lib_dir}")
        endif ()
        if (NOT DEFINED CMAKE_RUNTIME_OUTPUT_DIRECTORY)
            set_property(TARGET "${target_name}" PROPERTY RUNTIME_OUTPUT_DIRECTORY "${_bin_dir}")
        endif ()
    endif ()
endfunction()

#=============#
# Sub-targets #
#=============#

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/config.h.in"
    "${PROJECT_BINARY_DIR}/c_str_spanConfig.h"
    @ONLY
)

add_subdirectory(c_str_span)

if (C_STR_SPAN_BUILD_TESTING)
    if (c_str_span_IS_TOP_LEVEL)
        include(CTest)
        file(WRITE "${PROJECT_BINARY_DIR}/CTestCustom.cmake"
            [[set(CTEST_CUSTOM_COVERAGE_EXCLUDE ".*tests/.*" ".*test_.*" ".*test\.c" ".*CMakeFiles.*" ".*greatest.*")]] "\n"
        )
    else ()
        enable_testing()
    endif ()

    if (NOT c_str_span_IS_TOP_LEVEL OR BUILD_TESTING)
        add_subdirectory(c_str_span/tests)
    endif ()
endif ()

#===========#
# Install   #
#===========#

if (C_STR_SPAN_INSTALL)
    if (NOT CMAKE_CROSSCOMPILING)
        include(InstallRequiredSystemLibraries)
    endif ()

    if (c_str_span_IS_TOP_LEVEL)
        set(CPACK_BUNDLE_NAME "c_str_span")
        set(CPACK_PACKAGE_VENDOR "SamuelMarks")
        set(CPACK_PACKAGE_DESCRIPTION "UTF-8 replacement for C strings, supporting zero-copy use-cases (non-null-terminated).")
        set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${CPACK_PACKAGE_DESCRIPTION}")
        if (APPLE)
            set(CPACK_BUNDLE_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Info.plist")
            set(CPACK_BUNDLE_ICON "${CMAKE_CURRENT_SOURCE_DIR}/cmake/BundleIcon.icns")
            set(CPACK_PACKAGE_ICON "${CMAKE_CURRENT_SOURCE_DIR}/cmake/CustomVolumeIcon.icns")
        endif ()
        set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE-MIT")
        set(CPACK_PACKAGE_VERSION_MAJOR "${PROJECT_VERSION_MAJOR}")
        set(CPACK_PACKAGE_VERSION_MINOR "${PROJECT_VERSION_MINOR}")
        set(CPACK_PACKAGE_VERSION_PATCH "${PROJECT_VERSION_PATCH}")
        set(CPACK_RESOURCE_FILE_README "${CMAKE_CURRENT_SOURCE_DIR}/cmake/README.txt")
        set(CPACK_RESOURCE_FILE_WELCOME "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Welcome.txt")
        set(CPACK_PACKAGE_CONTACT "https://github.com/SamuelMarks/c-str-span")
        include(CPack)
    endif ()

    include(CMakePackageConfigHelpers)

    configure_package_config_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Config.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/c_str_spanConfig.cmake"
        INSTALL_DESTINATION "${CMAKE_INSTALL_DATADIR}/c_str_span"
        NO_SET_AND_CHECK_MACRO
        NO_CHECK_REQUIRED_COMPONENTS_MACRO
    )

    write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/c_str_spanConfigVersion.cmake"
        VERSION "${PROJECT_VERSION}"
        COMPATIBILITY AnyNewerVersion
    )

    install(
        FILES
            "${CMAKE_CURRENT_BINARY_DIR}/c_str_spanConfig.cmake"
            "${CMAKE_CURRENT_BINARY_DIR}/c_str_spanConfigVersion.cmake"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/c_str_span"
    )
endif ()
