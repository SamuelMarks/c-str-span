get_filename_component(EXEC_NAME "${CMAKE_CURRENT_SOURCE_DIR}" NAME)
set(EXEC_NAME "${PROJECT_NAME}_${EXEC_NAME}")

#=======================#
# Dependencies download #
#=======================#

include(FetchContent)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/patch_greatest.cmake" [[
file(READ CMakeLists.txt content)
string(REPLACE "CMAKE_SOURCE_DIR" "CMAKE_CURRENT_SOURCE_DIR" content "${content}")
string(REPLACE "include(InstallRequiredSystemLibraries)" "" content "${content}")
file(WRITE CMakeLists.txt "${content}")
]])

if (NOT TARGET greatest)
    if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../../greatest")
        message(STATUS "Fetching greatest from local directory")
        FetchContent_Declare(
            greatest
            SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../greatest"
        )
    else ()
        FetchContent_Declare(
            greatest
            URL https://github.com/SamuelMarks/greatest/archive/refs/heads/master.tar.gz
            DOWNLOAD_EXTRACT_TIMESTAMP true
            PATCH_COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_BINARY_DIR}/patch_greatest.cmake"
        )
    endif ()
    set(_old_build_testing "${BUILD_TESTING}")
    set(BUILD_TESTING OFF)
    if (NOT DEFINED CPACK_PACKAGE_DESCRIPTION_SUMMARY)
        set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "")
    endif ()
    FetchContent_MakeAvailable(greatest)
    set(BUILD_TESTING "${_old_build_testing}")
    unset(_old_build_testing)

    if (NOT TARGET greatest)
        add_library(greatest INTERFACE)
        target_include_directories(greatest INTERFACE "${greatest_SOURCE_DIR}")
    endif ()
endif ()

#===========#
# Configure #
#===========#

if (NOT DEFINED TARGET_ARCH)
    if (CMAKE_SYSTEM_PROCESSOR)
        set(TARGET_ARCH "${CMAKE_SYSTEM_PROCESSOR}")
    else ()
        set(TARGET_ARCH "${CMAKE_HOST_SYSTEM_PROCESSOR}")
    endif ()
endif ()
string(REGEX REPLACE "[^A-Za-z0-9_]" "_" TARGET_ARCH "${TARGET_ARCH}")

configure_file("configure.h.in" "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}_configure.h" @ONLY)

#=============#
# Test target #
#=============#

set(Header_Files "test_lib.h" "test_az_span.h" "c_str_span_crt_mock.h")
source_group("${EXEC_NAME} Header Files" FILES "${Header_Files}")

set(Source_Files "test.c" "test_az_span.c")
source_group("${EXEC_NAME} Source Files" FILES "${Source_Files}")

add_executable("${EXEC_NAME}" "${Header_Files}" "${Source_Files}")
c_str_span_configure_target("${EXEC_NAME}")

target_include_directories(
        "${EXEC_NAME}"
        BEFORE PRIVATE
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>"
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>"
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
)

target_link_libraries(
        "${EXEC_NAME}"
        PRIVATE
        "${PROJECT_NAME}::${PROJECT_NAME}"
        greatest
)

#=======#
# CTest #
#=======#

add_test(NAME "${EXEC_NAME}"
         COMMAND "${EXEC_NAME}"
         WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")

add_executable("${EXEC_NAME}_coverage" "test_coverage_main.c" "test_coverage.c" "c_str_span_crt_mock.h")
c_str_span_configure_target("${EXEC_NAME}_coverage")
target_include_directories(
        "${EXEC_NAME}_coverage"
        BEFORE PRIVATE
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>"
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/..>"
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>"
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
)
# Notice we DO NOT link ${PROJECT_NAME} because test_coverage.c #includes the C files directly
target_link_libraries("${EXEC_NAME}_coverage" PRIVATE greatest)
if (MATH_LIBRARY)
    target_link_libraries("${EXEC_NAME}_coverage" PRIVATE ${MATH_LIBRARY})
endif ()
add_test(NAME "${EXEC_NAME}_coverage"
         COMMAND "${EXEC_NAME}_coverage"
         WORKING_DIRECTORY "${PROJECT_BINARY_DIR}")
