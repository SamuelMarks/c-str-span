# Amalgamate.cmake

if (NOT DEFINED SRC_DIR OR NOT DEFINED OUT_FILE)
    message(FATAL_ERROR "Usage: cmake -DSRC_DIR=<dir> -DOUT_FILE=<file> -P Amalgamate.cmake")
endif ()

set(PROCESSED_FILES "")

function(_find_local_includes content out_matches)
    string(REGEX MATCHALL "#include[ \t]+\"c_str_[^\"]+\"" _matches "${content}")
    if (_matches)
        list(REMOVE_DUPLICATES _matches)
    endif ()
    set(${out_matches} "${_matches}" PARENT_SCOPE)
endfunction()

function(_extract_include_name directive out_name)
    string(REGEX REPLACE "^#include[ \t]+\"(c_str_[^\"]+)\"$" "\\1" _name "${directive}")
    set(${out_name} "${_name}" PARENT_SCOPE)
endfunction()

function(resolve_includes FILE_PATH OUTPUT_VAR)
    get_filename_component(FILE_NAME "${FILE_PATH}" NAME)
    list(FIND PROCESSED_FILES "${FILE_NAME}" _idx)
    if (_idx GREATER -1)
        set(${OUTPUT_VAR} "/* already included: ${FILE_NAME} */\n" PARENT_SCOPE)
        return()
    endif ()

    list(APPEND PROCESSED_FILES "${FILE_NAME}")
    set(PROCESSED_FILES "${PROCESSED_FILES}" PARENT_SCOPE)

    file(READ "${FILE_PATH}" file_content)
    _find_local_includes("${file_content}" matches)

    foreach (match IN LISTS matches)
        _extract_include_name("${match}" inc_file)
        if (EXISTS "${SRC_DIR}/${inc_file}")
            resolve_includes("${SRC_DIR}/${inc_file}" sub_content)
            string(REPLACE "${match}" "${sub_content}" file_content "${file_content}")
        else ()
            string(REPLACE "${match}" "/* stripped: ${inc_file} */" file_content "${file_content}")
        endif ()
    endforeach ()

    set(${OUTPUT_VAR} "/* ========================================================================= */\n/* Begin: ${FILE_NAME} */\n/* ========================================================================= */\n${file_content}\n" PARENT_SCOPE)
endfunction()

set(TOP_HEADERS
    c_str_span_log.h
    c_str_span_types.h
    c_str_result.h
    c_str_result_internal.h
    c_str_precondition.h
    c_str_precondition_internal.h
    c_str_hex_private.h
    c_str_span.h
    c_str_span_internal.h
    c_str_span_private.h
    c_str_span_printf.h
)

set(ALL_HEADERS_CONTENT "")
foreach (hdr IN LISTS TOP_HEADERS)
    resolve_includes("${SRC_DIR}/${hdr}" resolved)
    string(APPEND ALL_HEADERS_CONTENT "${resolved}")
endforeach ()

set(SOURCES
    c_str_span.c
    c_str_span_precondition.c
    c_str_span_printf.c
)

set(ALL_SOURCES_CONTENT "")
foreach (src IN LISTS SOURCES)
    file(READ "${SRC_DIR}/${src}" file_content)
    _find_local_includes("${file_content}" matches)
    foreach (match IN LISTS matches)
        _extract_include_name("${match}" inc_file)
        string(REPLACE "${match}" "/* amalgamated: ${inc_file} */" file_content "${file_content}")
    endforeach ()
    string(APPEND ALL_SOURCES_CONTENT "/* ========================================================================= */\n/* Begin: ${src} */\n/* ========================================================================= */\n${file_content}\n")
endforeach ()

file(WRITE "${OUT_FILE}" "/*
 * c-str-span Amalgamation (STB Style)
 *
 * To use this library, do this in *one* C or C++ file:
 *   #define C_STR_SPAN_IMPLEMENTATION
 *   #include \"c_str_span_amalgamation.h\"
 */

#ifndef C_STR_SPAN_AMALGAMATION_H
#define C_STR_SPAN_AMALGAMATION_H

#ifndef C_STR_SPAN_EXPORT
#define C_STR_SPAN_EXPORT
#endif

${ALL_HEADERS_CONTENT}
#endif /* C_STR_SPAN_AMALGAMATION_H */

#ifdef C_STR_SPAN_IMPLEMENTATION

${ALL_SOURCES_CONTENT}
#endif /* C_STR_SPAN_IMPLEMENTATION */
")
