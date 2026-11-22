cmake_minimum_required(VERSION 3.11...3.28)
if (POLICY CMP0069)
    cmake_policy(SET CMP0069 NEW)
endif ()
if (POLICY CMP0077)
    cmake_policy(SET CMP0077 NEW)
endif ()
if (POLICY CMP0091)
    cmake_policy(SET CMP0091 NEW)
endif ()
if (POLICY CMP0092)
    cmake_policy(SET CMP0092 NEW)
endif ()

if ((CMAKE_SYSTEM_NAME STREQUAL "Windows" OR CMAKE_SYSTEM_NAME STREQUAL "DOS")
        AND CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    set(CMAKE_OSX_ARCHITECTURES "")
endif ()
if (CMAKE_SYSTEM_NAME STREQUAL "Windows" AND CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    # Skip linking in compiler tests to prevent LNK1181 arm64.obj cross-compilation errors on macOS
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
endif ()

project(c_str_span VERSION 0.0.3 LANGUAGES C)

string(TOUPPER "${PROJECT_NAME}" PROJECT_PREFIX)
string(REPLACE "-" "_" PROJECT_PREFIX "${PROJECT_PREFIX}")

if (CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
    set(_c_str_span_is_top_level ON)
else ()
    set(_c_str_span_is_top_level OFF)
    # Prevent parent coverage instrumentation from leaking into subproject builds
    foreach (_flag_var
            CMAKE_C_FLAGS CMAKE_C_FLAGS_DEBUG CMAKE_C_FLAGS_RELEASE
            CMAKE_C_FLAGS_RELWITHDEBINFO CMAKE_C_FLAGS_MINSIZEREL
            CMAKE_SHARED_LINKER_FLAGS CMAKE_SHARED_LINKER_FLAGS_DEBUG)
        if (DEFINED ${_flag_var})
            string(REPLACE "--coverage" "" ${_flag_var} "${${_flag_var}}")
            string(REPLACE "-fprofile-arcs" "" ${_flag_var} "${${_flag_var}}")
            string(REPLACE "-ftest-coverage" "" ${_flag_var} "${${_flag_var}}")
        endif ()
    endforeach ()
endif ()

if (CMAKE_SYSTEM_NAME STREQUAL "DOS" AND NOT DEFINED CMAKE_INSTALL_LIBDIR)
    set(CMAKE_INSTALL_LIBDIR "lib" CACHE PATH "Object code libraries")
endif ()
include(GNUInstallDirs)

#===========#
# Options   #
#===========#

set(_c_str_span_default_testing "${_c_str_span_is_top_level}")
foreach (_test_alias
        "${PROJECT_PREFIX}_TESTING"
        "BUILD_TESTING_${PROJECT_PREFIX}"
        "${PROJECT_NAME}_TESTING"
        "BUILD_TESTING_${PROJECT_NAME}")
    if (DEFINED ${_test_alias})
        set(_c_str_span_default_testing "${${_test_alias}}")
    endif ()
endforeach ()
option(${PROJECT_PREFIX}_BUILD_TESTING "Build ${PROJECT_NAME} tests" "${_c_str_span_default_testing}")
option(${PROJECT_PREFIX}_INSTALL "Generate install and packaging targets for ${PROJECT_NAME}" "${_c_str_span_is_top_level}")
option(PRECONDITIONS "Enable precondition checking" ON)
option(${PROJECT_PREFIX}_COVERAGE "Enable code coverage" OFF)
option(CODE_COVERAGE "Enable code coverage" OFF)
option(${PROJECT_PREFIX}_LTO "Enable Link-Time Optimization (LTO)" OFF)

set(${PROJECT_PREFIX}_CRT_LINKAGE "" CACHE STRING "MSVC CRT Linkage: Static, Shared, or empty for default")
if (DEFINED CDD_CRT_LINKAGE AND NOT CDD_CRT_LINKAGE STREQUAL "")
    set(${PROJECT_PREFIX}_CRT_LINKAGE "${CDD_CRT_LINKAGE}" CACHE STRING "MSVC CRT Linkage: Static, Shared, or empty for default" FORCE)
endif ()

set(${PROJECT_PREFIX}_MSVC_RTC "" CACHE STRING "MSVC Runtime Checks: RTC1, RTCs, RTCu, RTCsu, RTCus, OFF, or empty")
if (DEFINED CDD_MSVC_RTC AND NOT CDD_MSVC_RTC STREQUAL "")
    set(${PROJECT_PREFIX}_MSVC_RTC "${CDD_MSVC_RTC}" CACHE STRING "MSVC Runtime Checks: RTC1, RTCs, RTCu, RTCsu, RTCus, OFF, or empty" FORCE)
endif ()

set(${PROJECT_PREFIX}_CHARSET "" CACHE STRING "Character set: UNICODE, ANSI, or empty for default")
if (DEFINED CDD_CHARSET AND NOT CDD_CHARSET STREQUAL "")
    set(${PROJECT_PREFIX}_CHARSET "${CDD_CHARSET}" CACHE STRING "Character set: UNICODE, ANSI, or empty for default" FORCE)
endif ()

set(${PROJECT_PREFIX}_THREADING "" CACHE STRING "Threading mode: ON/Multi, OFF/Single, or empty for default")
if (DEFINED CDD_THREADING AND NOT CDD_THREADING STREQUAL "")
    set(${PROJECT_PREFIX}_THREADING "${CDD_THREADING}" CACHE STRING "Threading mode: ON/Multi, OFF/Single, or empty for default" FORCE)
endif ()

set(${PROJECT_PREFIX}_DEPS "" CACHE STRING "Dependency resolution strategy")
if (DEFINED CDD_DEPS AND NOT CDD_DEPS STREQUAL "")
    set(${PROJECT_PREFIX}_DEPS "${CDD_DEPS}" CACHE STRING "Dependency resolution strategy" FORCE)
endif ()

foreach (_fc_var
        FETCHCONTENT_SOURCE_DIR_C-ABSTRACT-HTTP
        FETCHCONTENT_SOURCE_DIR_C-ORM
        FETCHCONTENT_SOURCE_DIR_C-STR-SPAN
        FETCHCONTENT_SOURCE_DIR_C89STRINGUTILS
        FETCHCONTENT_SOURCE_DIR_CDD-C
        FETCHCONTENT_SOURCE_DIR_CFS
        FETCHCONTENT_SOURCE_DIR_PARSON)
    if (DEFINED ${_fc_var})
        set(_c_str_span_unused_fc "${${_fc_var}}")
    endif ()
endforeach ()
unset(_c_str_span_unused_fc)

#===============#
# Compiler args #
#===============#

set(_c_str_span_dos_watcom_c_flags FALSE)
set(_c_str_span_dos_watcom_link_flags FALSE)
if (CMAKE_SYSTEM_NAME STREQUAL "DOS" AND CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
    get_filename_component(_ow_cc_name "${CMAKE_C_COMPILER}" NAME)
    if (_ow_cc_name MATCHES [[^wcl(\.exe)?$]])
        if (NOT CMAKE_C_FLAGS MATCHES "(^| )-m[smlchf]( |$)")
            set(_c_str_span_dos_watcom_c_flags TRUE)
        endif ()
        if (NOT CMAKE_EXE_LINKER_FLAGS MATCHES "stack=")
            set(_c_str_span_dos_watcom_link_flags TRUE)
        endif ()
    endif ()
endif ()

if (MSVC)
    if (CMAKE_C_FLAGS MATCHES "[/-]W[0-4]")
        string(REGEX REPLACE "[/-]W[0-4]" "" CMAKE_C_FLAGS "${CMAKE_C_FLAGS}")
    endif ()

    foreach (_flag_var
            CMAKE_C_FLAGS CMAKE_C_FLAGS_DEBUG CMAKE_C_FLAGS_RELEASE
            CMAKE_C_FLAGS_MINSIZEREL CMAKE_C_FLAGS_RELWITHDEBINFO)
        string(REGEX REPLACE "[/-]M[TD]d?" "" ${_flag_var} "${${_flag_var}}")
    endforeach ()

    string(TOUPPER "${${PROJECT_PREFIX}_CRT_LINKAGE}" _crt_linkage_upper)
    if (_crt_linkage_upper STREQUAL "STATIC")
        set(_c_str_span_msvc_runtime_library "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    elseif (_crt_linkage_upper STREQUAL "SHARED")
        set(_c_str_span_msvc_runtime_library "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
    elseif (DEFINED CMAKE_MSVC_RUNTIME_LIBRARY AND NOT CMAKE_MSVC_RUNTIME_LIBRARY STREQUAL "")
        set(_c_str_span_msvc_runtime_library "${CMAKE_MSVC_RUNTIME_LIBRARY}")
    elseif ((DEFINED VCPKG_CRT_LINKAGE AND VCPKG_CRT_LINKAGE STREQUAL "static")
            OR (DEFINED VCPKG_TARGET_TRIPLET AND VCPKG_TARGET_TRIPLET MATCHES "-static$" AND NOT DEFINED VCPKG_CRT_LINKAGE))
        set(_c_str_span_msvc_runtime_library "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    else ()
        set(_c_str_span_msvc_runtime_library "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
    endif ()

    string(TOUPPER "${${PROJECT_PREFIX}_MSVC_RTC}" _msvc_rtc_upper)
    if (_msvc_rtc_upper STREQUAL "OFF" OR _msvc_rtc_upper STREQUAL "NONE"
            OR ${PROJECT_PREFIX}_MSVC_RTC MATCHES "^RTC(1|s|u|su|us)$")
        foreach (_flag_var
                CMAKE_C_FLAGS CMAKE_C_FLAGS_DEBUG CMAKE_C_FLAGS_RELEASE
                CMAKE_C_FLAGS_MINSIZEREL CMAKE_C_FLAGS_RELWITHDEBINFO)
            string(REGEX REPLACE "[/-]RTC[1su]+" "" ${_flag_var} "${${_flag_var}}")
        endforeach ()
    endif ()
endif ()

add_library("${PROJECT_NAME}_compiler_flags" INTERFACE)
if ((NOT DEFINED MSVC_VERSION OR MSVC_VERSION GREATER 1900)
        AND NOT CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
    target_compile_features("${PROJECT_NAME}_compiler_flags" INTERFACE "c_std_90")
endif ()
if (_c_str_span_dos_watcom_c_flags)
    target_compile_options(
            "${PROJECT_NAME}_compiler_flags"
            INTERFACE
            "$<BUILD_INTERFACE:-mm;-zm;-zc;-zt=128>"
    )
endif ()
if (CMAKE_VERSION VERSION_GREATER_EQUAL "3.15")
    set(_gcc_like "$<AND:$<OR:$<C_COMPILER_ID:GNU>,$<C_COMPILER_ID:LCC>>,$<NOT:$<BOOL:${MSVC}>>>")
    set(_clang_like "$<AND:$<OR:$<C_COMPILER_ID:ARMClang>,$<C_COMPILER_ID:AppleClang>,$<C_COMPILER_ID:Clang>>,$<NOT:$<BOOL:${MSVC}>>>")
    set(_msvc "$<OR:$<C_COMPILER_ID:MSVC>,$<AND:$<C_COMPILER_ID:Clang>,$<BOOL:${MSVC}>>>")
    target_compile_options(
            "${PROJECT_NAME}_compiler_flags"
            INTERFACE
            "$<${_gcc_like}:$<BUILD_INTERFACE:-Werror;-Wall;-Wextra;-Wpedantic;-Wshadow;-Wformat=2;-Wconversion;-Wsign-conversion;-Wcast-align;-Wstrict-prototypes;-Wold-style-definition;-Wmissing-prototypes;-Wmissing-declarations;-Wundef;-Wpointer-arith;-Wcast-qual;-Wwrite-strings>>"
            "$<${_clang_like}:$<BUILD_INTERFACE:-Werror;-Wall;-Wextra;-Wpedantic;-Wshadow;-Wformat=2;-Wconversion;-Wsign-conversion;-Wcast-align;-Wstrict-prototypes;-Wold-style-definition;-Wmissing-prototypes;-Wmissing-declarations;-Wundef;-Wpointer-arith;-Wcast-qual;-Wwrite-strings;-Wshorten-64-to-32>>"
            "$<${_msvc}:$<BUILD_INTERFACE:-W4;-WX;$<$<VERSION_GREATER_EQUAL:$<C_COMPILER_VERSION>,19.10>:-permissive->>>"
    )
    if (${PROJECT_PREFIX}_COVERAGE OR CODE_COVERAGE)
        target_compile_options(
                "${PROJECT_NAME}_compiler_flags"
                INTERFACE
                "$<$<AND:$<OR:${_gcc_like},${_clang_like}>,$<CONFIG:Debug>>:$<BUILD_INTERFACE:-fprofile-arcs;-ftest-coverage>>"
        )
        target_link_options(
                "${PROJECT_NAME}_compiler_flags"
                INTERFACE
                "$<$<AND:$<OR:${_gcc_like},${_clang_like}>,$<CONFIG:Debug>>:$<BUILD_INTERFACE:--coverage>>"
        )
    endif ()
endif ()
if (MSVC AND ${PROJECT_PREFIX}_MSVC_RTC MATCHES "^RTC(1|s|u|su|us)$")
    target_compile_options(
            "${PROJECT_NAME}_compiler_flags"
            INTERFACE
            "$<BUILD_INTERFACE:$<$<CONFIG:Debug>:/${${PROJECT_PREFIX}_MSVC_RTC}>>"
    )
endif ()
if (MINGW)
    target_compile_definitions(
            "${PROJECT_NAME}_compiler_flags"
            INTERFACE
            "$<BUILD_INTERFACE:__USE_MINGW_ANSI_STDIO=1>"
    )
endif ()

string(TOUPPER "${${PROJECT_PREFIX}_CHARSET}" _charset_upper)
if (_charset_upper STREQUAL "UNICODE")
    target_compile_definitions(
            "${PROJECT_NAME}_compiler_flags"
            INTERFACE
            "$<BUILD_INTERFACE:UNICODE;_UNICODE>"
    )
elseif (_charset_upper STREQUAL "ANSI" OR _charset_upper STREQUAL "MBCS")
    if (WIN32 OR MSVC)
        target_compile_definitions(
                "${PROJECT_NAME}_compiler_flags"
                INTERFACE
                "$<BUILD_INTERFACE:_MBCS>"
        )
    endif ()
endif ()

string(TOUPPER "${${PROJECT_PREFIX}_THREADING}" _threading_upper)
if (_threading_upper STREQUAL "ON" OR _threading_upper STREQUAL "MULTI" OR _threading_upper STREQUAL "MULTITHREADED")
    target_compile_definitions(
            "${PROJECT_NAME}_compiler_flags"
            INTERFACE
            "$<BUILD_INTERFACE:C_STR_SPAN_MULTI_THREADED=1>"
    )
elseif (_threading_upper STREQUAL "OFF" OR _threading_upper STREQUAL "SINGLE" OR _threading_upper STREQUAL "SINGLETHREADED")
    target_compile_definitions(
            "${PROJECT_NAME}_compiler_flags"
            INTERFACE
            "$<BUILD_INTERFACE:C_STR_SPAN_SINGLE_THREADED=1>"
    )
endif ()

set(_c_str_span_ipo_supported FALSE)
set(_c_str_span_use_lld FALSE)
if (CMAKE_INTERPROCEDURAL_OPTIMIZATION OR ${PROJECT_PREFIX}_LTO)
    if (CMAKE_C_COMPILER_ID STREQUAL "Clang" AND NOT APPLE AND NOT MSVC AND NOT WIN32)
        find_program(_c_str_span_lld_prog NAMES ld.lld lld)
        if (_c_str_span_lld_prog)
            set(_c_str_span_use_lld TRUE)
        endif ()
    endif ()
    include(CheckIPOSupported)
    if (_c_str_span_use_lld)
        set(_saved_exe_linker "${CMAKE_EXE_LINKER_FLAGS}")
        set(_saved_shared_linker "${CMAKE_SHARED_LINKER_FLAGS}")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fuse-ld=lld")
        set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -fuse-ld=lld")
    endif ()
    check_ipo_supported(RESULT _c_str_span_ipo_supported)
    if (_c_str_span_use_lld)
        set(CMAKE_EXE_LINKER_FLAGS "${_saved_exe_linker}")
        set(CMAKE_SHARED_LINKER_FLAGS "${_saved_shared_linker}")
        unset(_saved_exe_linker)
        unset(_saved_shared_linker)
    endif ()
endif ()

function(c_str_span_configure_target target_name)
    target_link_libraries("${target_name}" PRIVATE "$<BUILD_INTERFACE:${PROJECT_NAME}_compiler_flags>")

    set_target_properties("${target_name}" PROPERTIES
            C_STANDARD 90
            C_VISIBILITY_PRESET hidden
            VISIBILITY_INLINES_HIDDEN ON
    )
    if (NOT CMAKE_C_COMPILER_ID STREQUAL "OpenWatcom")
        set_property(TARGET "${target_name}" PROPERTY C_EXTENSIONS OFF)
        if (NOT DEFINED MSVC_VERSION OR MSVC_VERSION GREATER 1900)
            set_property(TARGET "${target_name}" PROPERTY C_STANDARD_REQUIRED ON)
        endif ()
    endif ()

    if (MSVC AND DEFINED _c_str_span_msvc_runtime_library)
        set_property(TARGET "${target_name}" PROPERTY MSVC_RUNTIME_LIBRARY "${_c_str_span_msvc_runtime_library}")
    endif ()

    get_target_property(_target_type "${target_name}" TYPE)
    if (_c_str_span_ipo_supported)
        set_property(TARGET "${target_name}" PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
        if (_c_str_span_use_lld AND (_target_type STREQUAL "EXECUTABLE" OR _target_type STREQUAL "SHARED_LIBRARY" OR _target_type STREQUAL "MODULE_LIBRARY"))
            if (CMAKE_VERSION VERSION_GREATER_EQUAL "3.13")
                target_link_options("${target_name}" PRIVATE "-fuse-ld=lld")
            else ()
                set_property(TARGET "${target_name}" APPEND_STRING PROPERTY LINK_FLAGS " -fuse-ld=lld")
            endif ()
        endif ()
    endif ()

    if (_c_str_span_dos_watcom_link_flags AND _target_type STREQUAL "EXECUTABLE")
        if (CMAKE_VERSION VERSION_GREATER_EQUAL "3.13")
            target_link_options("${target_name}" PRIVATE "SHELL:option stack=16384")
        else ()
            set_property(TARGET "${target_name}" APPEND_STRING PROPERTY LINK_FLAGS " option stack=16384")
        endif ()
    endif ()

    if (_c_str_span_is_top_level)
        if (CMAKE_SYSTEM_NAME STREQUAL "Windows"
                OR CMAKE_SYSTEM_NAME STREQUAL "CYGWIN"
                OR CMAKE_SYSTEM_NAME MATCHES "MINGW.*")
            set(_default_archive_dir "${PROJECT_BINARY_DIR}")
            set(_default_runtime_dir "${PROJECT_BINARY_DIR}")
            set(_default_library_dir "${PROJECT_BINARY_DIR}")
        else ()
            set(_default_archive_dir "${PROJECT_BINARY_DIR}/lib")
            set(_default_runtime_dir "${PROJECT_BINARY_DIR}/bin")
            set(_default_library_dir "${PROJECT_BINARY_DIR}/lib")
        endif ()
        if (NOT DEFINED CMAKE_ARCHIVE_OUTPUT_DIRECTORY)
            set_property(TARGET "${target_name}" PROPERTY ARCHIVE_OUTPUT_DIRECTORY "${_default_archive_dir}")
        endif ()
        if (NOT DEFINED CMAKE_RUNTIME_OUTPUT_DIRECTORY)
            set_property(TARGET "${target_name}" PROPERTY RUNTIME_OUTPUT_DIRECTORY "${_default_runtime_dir}")
        endif ()
        if (NOT DEFINED CMAKE_LIBRARY_OUTPUT_DIRECTORY)
            set_property(TARGET "${target_name}" PROPERTY LIBRARY_OUTPUT_DIRECTORY "${_default_library_dir}")
        endif ()
    endif ()
endfunction()

#===========#
# Configure #
#===========#

if (NOT WIN32 AND NOT MSVC AND NOT CMAKE_SYSTEM_NAME STREQUAL "DOS")
    find_library(MATH_LIBRARY m)
endif ()

configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/config.h.in"
        "${PROJECT_BINARY_DIR}/${PROJECT_NAME}Config.h"
)

#=============#
# Sub-targets #
#=============#

add_subdirectory("${PROJECT_NAME}")

if (${PROJECT_PREFIX}_BUILD_TESTING)
    if (_c_str_span_is_top_level)
        include(CTest)
        file(WRITE "${PROJECT_BINARY_DIR}/CTestCustom.cmake"
            [[set(CTEST_CUSTOM_COVERAGE_EXCLUDE ".*tests/.*" ".*test_.*" ".*test\.c" ".*CMakeFiles.*" ".*greatest.*")]] "
"
        )
        if (BUILD_TESTING)
            message(STATUS "TESTS ENABLED")
            add_subdirectory("${PROJECT_NAME}/tests")
        else ()
            message(STATUS "TESTS DISABLED: BUILD_TESTING is OFF")
        endif ()
    else ()
        enable_testing()
        add_subdirectory("${PROJECT_NAME}/tests")
    endif ()
elseif (_c_str_span_is_top_level)
    message(STATUS "TESTS DISABLED: ${PROJECT_PREFIX}_BUILD_TESTING is OFF")
endif ()

#===========#
# Install   #
#===========#

if (${PROJECT_PREFIX}_INSTALL)
    install(
            FILES "${PROJECT_BINARY_DIR}/${PROJECT_NAME}Config.h"
            DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    )
    if (NOT CMAKE_CROSSCOMPILING)
        include(InstallRequiredSystemLibraries)
    endif ()

    if (_c_str_span_is_top_level)
        set(CPACK_BUNDLE_NAME "${PROJECT_NAME}")
        set(CPACK_PACKAGE_VENDOR "SamuelMarks")
        set(CPACK_PACKAGE_DESCRIPTION "UTF-8 replacement for C strings, supporting zero-copy use-cases (non-null-terminated).")
        set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${CPACK_PACKAGE_DESCRIPTION}")
        if (APPLE)
            set(CPACK_BUNDLE_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Info.plist")
            set(CPACK_BUNDLE_ICON "${CMAKE_CURRENT_SOURCE_DIR}/cmake/BundleIcon.icns")
            set(CPACK_PACKAGE_ICON "${CMAKE_CURRENT_SOURCE_DIR}/cmake/CustomVolumeIcon.icns")
        endif ()
        set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE-MIT")
        set(CPACK_PACKAGE_VERSION_MAJOR "${${PROJECT_NAME}_VERSION_MAJOR}")
        set(CPACK_PACKAGE_VERSION_MINOR "${${PROJECT_NAME}_VERSION_MINOR}")
        set(CPACK_PACKAGE_VERSION_PATCH "${${PROJECT_NAME}_VERSION_PATCH}")
        set(CPACK_RESOURCE_FILE_README "${CMAKE_CURRENT_SOURCE_DIR}/cmake/README.txt")
        set(CPACK_RESOURCE_FILE_WELCOME "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Welcome.txt")
        set(CPACK_PACKAGE_CONTACT "https://github.com/SamuelMarks/c-str-span")
        include(CPack)
    endif ()

    include(CMakePackageConfigHelpers)

    configure_package_config_file(
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Config.cmake.in"
            "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake"
            INSTALL_DESTINATION "${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME}"
            NO_SET_AND_CHECK_MACRO
            NO_CHECK_REQUIRED_COMPONENTS_MACRO
    )

    write_basic_package_version_file(
            "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake"
            VERSION "${${PROJECT_NAME}_VERSION}"
            COMPATIBILITY AnyNewerVersion
    )

    install(
            FILES
            "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake"
            "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME}"
    )
endif ()
