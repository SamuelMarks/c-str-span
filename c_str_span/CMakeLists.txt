set(_c_str_span_headers
    c_str_hex_private.h
    c_str_precondition.h
    c_str_precondition_internal.h
    c_str_result.h
    c_str_result_internal.h
    c_str_span.h
    c_str_span_internal.h
    c_str_span_log.h
    c_str_span_printf.h
    c_str_span_private.h
    c_str_span_stdbool.h
    c_str_span_stdint.h
    c_str_span_types.h
)

set(_c_str_span_sources
    c_str_span.c
    c_str_span_precondition.c
    c_str_span_printf.c
)

if (CMAKE_SYSTEM_NAME STREQUAL "DOS")
    add_library(c_str_span STATIC)
elseif (DEFINED C_STR_SPAN_BUILD_SHARED_LIBS)
    if (C_STR_SPAN_BUILD_SHARED_LIBS)
        add_library(c_str_span SHARED)
    else ()
        add_library(c_str_span STATIC)
    endif ()
else ()
    add_library(c_str_span)
endif ()
if (NOT TARGET c_str_span::c_str_span)
    add_library(c_str_span::c_str_span ALIAS c_str_span)
endif ()

target_sources(c_str_span PRIVATE ${_c_str_span_headers} ${_c_str_span_sources})
source_group("Header Files" FILES ${_c_str_span_headers})
source_group("Source Files" FILES ${_c_str_span_sources})

c_str_span_configure_target(c_str_span)

get_target_property(_c_str_span_type c_str_span TYPE)
if (_c_str_span_type STREQUAL "STATIC_LIBRARY")
    target_compile_definitions(c_str_span PUBLIC C_STR_SPAN_STATIC_DEFINE)
endif ()
unset(_c_str_span_type)

if (NOT PRECONDITIONS)
    target_compile_definitions(c_str_span PUBLIC AZ_NO_PRECONDITION_CHECKING)
endif ()

include(GenerateExportHeader)
generate_export_header(c_str_span)

target_include_directories(c_str_span PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>"
    "$<BUILD_INTERFACE:${PROJECT_BINARY_DIR}>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)

set_target_properties(c_str_span PROPERTIES
    LINKER_LANGUAGE C
    VERSION "${PROJECT_VERSION}"
    SOVERSION "${PROJECT_VERSION_MAJOR}"
)

if (C_STR_SPAN_BUILD_AMALGAMATION)
    set(_amal_out "${CMAKE_CURRENT_BINARY_DIR}/c_str_span_amalgamation.h")
    add_custom_command(
        OUTPUT "${_amal_out}"
        COMMAND "${CMAKE_COMMAND}"
            "-DSRC_DIR=${CMAKE_CURRENT_SOURCE_DIR}"
            "-DOUT_FILE=${_amal_out}"
            -P "${PROJECT_SOURCE_DIR}/cmake/Amalgamate.cmake"
        DEPENDS
            "${PROJECT_SOURCE_DIR}/cmake/Amalgamate.cmake"
            ${_c_str_span_headers}
            ${_c_str_span_sources}
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "Generating STB-style amalgamation: ${_amal_out}"
        VERBATIM
    )
    add_custom_target(c_str_span_amalgamation ALL DEPENDS "${_amal_out}")
    if (C_STR_SPAN_INSTALL)
        install(FILES "${_amal_out}" DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
    endif ()
    unset(_amal_out)
endif ()

if (C_STR_SPAN_INSTALL)
    install(TARGETS c_str_span
        EXPORT c_str_spanTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    )
    install(EXPORT c_str_spanTargets
        NAMESPACE c_str_span::
        DESTINATION "${CMAKE_INSTALL_DATADIR}/c_str_span"
    )
    install(FILES
        ${_c_str_span_headers}
        "${CMAKE_CURRENT_BINARY_DIR}/c_str_span_export.h"
        "${PROJECT_BINARY_DIR}/c_str_spanConfig.h"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    )
endif ()

unset(_c_str_span_headers)
unset(_c_str_span_sources)
