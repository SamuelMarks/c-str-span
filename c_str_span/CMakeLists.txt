get_filename_component(LIBRARY_NAME "${CMAKE_CURRENT_SOURCE_DIR}" NAME)

set(Header_Files
        "c_str_span_log.h"
        "c_str_hex_private.h"
        "c_str_precondition.h"
        "c_str_precondition_internal.h"
        "c_str_result.h"
        "c_str_result_internal.h"
        "c_str_span.h"
        "c_str_span_internal.h"
        "c_str_span_printf.h"
        "c_str_span_private.h"
        "c_str_span_stdbool.h"
        "c_str_span_types.h"
)
if (MSVC AND MSVC_VERSION LESS 1600) # MSVC < 2010
    list(APPEND Header_Files "c_str_span_stdint.h")
endif ()
source_group("Header Files" FILES "${Header_Files}")

set(Source_Files
        "c_str_span.c"
        "c_str_span_precondition.c"
        "c_str_span_printf.c"
)
source_group("Source Files" FILES "${Source_Files}")

option(C_STR_SPAN_BUILD_AMALGAMATION "Generate header-only amalgamation (STB-style)" OFF)

if (CMAKE_SYSTEM_NAME STREQUAL "DOS")
    add_library("${LIBRARY_NAME}" STATIC "${Header_Files}" "${Source_Files}")
else ()
    add_library("${LIBRARY_NAME}" "${Header_Files}" "${Source_Files}")
endif ()
if (NOT TARGET "${PROJECT_NAME}::${LIBRARY_NAME}")
    add_library("${PROJECT_NAME}::${LIBRARY_NAME}" ALIAS "${LIBRARY_NAME}")
endif ()

c_str_span_configure_target("${LIBRARY_NAME}")

get_target_property(LIBRARY_TYPE "${LIBRARY_NAME}" TYPE)
if (LIBRARY_TYPE STREQUAL "STATIC_LIBRARY")
    target_compile_definitions("${LIBRARY_NAME}" PUBLIC C_STR_SPAN_STATIC_DEFINE)
endif ()

if (NOT PRECONDITIONS)
    target_compile_definitions("${LIBRARY_NAME}" PUBLIC AZ_NO_PRECONDITION_CHECKING)
endif ()

if (MATH_LIBRARY)
    target_link_libraries("${LIBRARY_NAME}" PUBLIC ${MATH_LIBRARY})
endif ()

include(GenerateExportHeader)
set(_export_file "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}_export.h")
generate_export_header("${LIBRARY_NAME}" EXPORT_FILE_NAME "${_export_file}")

target_include_directories(
        "${LIBRARY_NAME}"
        PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>"
        "$<BUILD_INTERFACE:${PROJECT_BINARY_DIR}>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)

set_target_properties(
        "${LIBRARY_NAME}"
        PROPERTIES
        LINKER_LANGUAGE C
        VERSION "${${PROJECT_NAME}_VERSION}"
        SOVERSION "${${PROJECT_NAME}_VERSION_MAJOR}"
)

if (C_STR_SPAN_BUILD_AMALGAMATION)
    set(AMAL_OUT "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}_amalgamation.h")
    execute_process(
        COMMAND "${CMAKE_COMMAND}"
            "-DSRC_DIR=${CMAKE_CURRENT_SOURCE_DIR}"
            "-DOUT_FILE=${AMAL_OUT}"
            -P "${PROJECT_SOURCE_DIR}/cmake/Amalgamate.cmake"
    )
    add_custom_target(${LIBRARY_NAME}_amalgamation ALL
        COMMAND "${CMAKE_COMMAND}"
            "-DSRC_DIR=${CMAKE_CURRENT_SOURCE_DIR}"
            "-DOUT_FILE=${AMAL_OUT}"
            -P "${PROJECT_SOURCE_DIR}/cmake/Amalgamate.cmake"
        DEPENDS ${Header_Files} ${Source_Files}
        COMMENT "Generating STB-style amalgamation: ${AMAL_OUT}"
    )
    if (${PROJECT_PREFIX}_INSTALL)
        install(FILES "${AMAL_OUT}" DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
    endif ()
endif ()

#=========#
# Install #
#=========#

if (${PROJECT_PREFIX}_INSTALL)
    install(TARGETS "${LIBRARY_NAME}"
            EXPORT "${LIBRARY_NAME}Targets"
            ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
            LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
            RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
    install(EXPORT "${LIBRARY_NAME}Targets"
            NAMESPACE "${PROJECT_NAME}::"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME}")

    install(FILES ${Header_Files} "c_str_span_stdint.h" "${_export_file}"
            DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
endif ()
