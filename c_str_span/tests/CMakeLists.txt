function(_c_str_span_acquire_greatest)
    if (TARGET greatest)
        return()
    endif ()

    include(FetchContent)
    set(_greatest_local "${CMAKE_CURRENT_SOURCE_DIR}/../../../greatest")
    set(_fc_args "")
    if (CMAKE_VERSION VERSION_GREATER_EQUAL "3.18")
        list(APPEND _fc_args SOURCE_SUBDIR __nonexistent_subdir__)
    endif ()

    if (NOT FETCHCONTENT_SOURCE_DIR_GREATEST AND EXISTS "${_greatest_local}/greatest.h")
        message(STATUS "Fetching greatest from local directory")
        FetchContent_Declare(greatest SOURCE_DIR "${_greatest_local}" ${_fc_args})
    else ()
        if (CMAKE_VERSION VERSION_GREATER_EQUAL "3.24")
            list(APPEND _fc_args DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
        endif ()
        FetchContent_Declare(
            greatest
            URL "https://github.com/SamuelMarks/greatest/archive/refs/heads/master.tar.gz"
            ${_fc_args}
        )
    endif ()

    if (CMAKE_VERSION VERSION_GREATER_EQUAL "3.18")
        FetchContent_MakeAvailable(greatest)
    else ()
        FetchContent_GetProperties(greatest)
        if (NOT greatest_POPULATED)
            FetchContent_Populate(greatest)
        endif ()
    endif ()

    add_library(greatest INTERFACE)
    target_include_directories(greatest INTERFACE "${greatest_SOURCE_DIR}")
endfunction()

function(_c_str_span_configure_test_header)
    if (DEFINED TARGET_ARCH AND NOT "${TARGET_ARCH}" STREQUAL "")
        set(_arch "${TARGET_ARCH}")
    elseif (CMAKE_SYSTEM_PROCESSOR)
        set(_arch "${CMAKE_SYSTEM_PROCESSOR}")
    elseif (CMAKE_HOST_SYSTEM_PROCESSOR)
        set(_arch "${CMAKE_HOST_SYSTEM_PROCESSOR}")
    else ()
        set(_arch "UNKNOWN")
    endif ()
    string(REGEX REPLACE "[^A-Za-z0-9_]" "_" TARGET_ARCH "${_arch}")
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/configure.h.in"
        "${CMAKE_CURRENT_BINARY_DIR}/c_str_span_configure.h"
        @ONLY
    )
endfunction()

function(_c_str_span_add_test target_name)
    add_executable("${target_name}")
    target_sources("${target_name}" PRIVATE ${ARGN})
    c_str_span_configure_target("${target_name}")
    target_include_directories("${target_name}" BEFORE PRIVATE
        "${CMAKE_CURRENT_BINARY_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    target_link_libraries("${target_name}" PRIVATE greatest)
    add_test(
        NAME "${target_name}"
        COMMAND "${target_name}"
        WORKING_DIRECTORY "${PROJECT_BINARY_DIR}"
    )
endfunction()

_c_str_span_acquire_greatest()
_c_str_span_configure_test_header()

_c_str_span_add_test(c_str_span_tests
    c_str_span_crt_mock.h
    test.c
    test_az_span.c
    test_az_span.h
    test_lib.h
)
target_link_libraries(c_str_span_tests PRIVATE c_str_span::c_str_span)

# test_coverage.c #includes the library .c files directly instead of linking c_str_span
_c_str_span_add_test(c_str_span_tests_coverage
    c_str_span_crt_mock.h
    test_coverage.c
    test_coverage_main.c
)
target_include_directories(c_str_span_tests_coverage PRIVATE
    "$<TARGET_PROPERTY:c_str_span,INTERFACE_INCLUDE_DIRECTORIES>"
)
