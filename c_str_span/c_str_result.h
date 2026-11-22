
/* Copyright (c) Microsoft Corporation. All rights reserved.
 * SPDX-License-Identifier: MIT */

/**
 * @file
 *
 * @brief Definition of int and helper functions.
 *
 * @note You MUST NOT use any symbols (macros, functions, structures, enums,
 * etc.) prefixed with an underscore ('_') directly in your application code.
 * These symbols are part of Azure SDK's internal implementation; we do not
 * document these symbols and they are subject to change in future versions of
 * the SDK which would break your code.
 */

#ifndef C_STR_SPAN_RESULT_H
#define C_STR_SPAN_RESULT_H

/* clang-format off */
#if defined(_MSC_VER) && _MSC_VER < 1600
#include "c_str_span_stdint.h"
#else
#include <stdint.h>
#endif /* defined(_MSC_VER) && _MSC_VER < 1600 */

#include <limits.h>
#include <string.h>

#include "c_str_span_stdbool.h"
#include "c_str_span_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
/*#include <azure/core/_az_cfg_prefix.h>*/

/**
 * @brief Macro to get the string representation of an error code.
 *
 * @param rc The error code.
 * @param buf The buffer to store the error string.
 * @param size The size of the buffer.
 */
#if defined(_MSC_VER)
#define C_STR_SPAN_STRERROR(rc, buf, size)                                     \
  ((buf) != NULL && (size) > 0 && (rc) != 0 ? "Error" : "Error")
#else
#define C_STR_SPAN_STRERROR(rc, buf, size)                                     \
  ((buf) != NULL && (size) > 0 && (rc) != 0 ? "Error" : "Error")
#endif

enum {
  _az_FACILITY_CORE = 0x1,
  _az_FACILITY_CORE_PLATFORM = 0x2,
  _az_FACILITY_CORE_JSON = 0x3,
  _az_FACILITY_CORE_HTTP = 0x4,
  _az_FACILITY_IOT = 0x5,
  _az_FACILITY_IOT_MQTT = 0x6,
  _az_FACILITY_ULIB = 0x7
};

/**
 * @brief The type represents the various success and error conditions.
 *
 * @note See the following `int` values from various headers:
 * - az_result_core
 * - az_result_iot
 */

/* int Bits: */
/* - 31 Severity (0 - success, 1 - failure). */
/* - 16..30 Facility. */
/* - 0..15 Code. */

#if defined(INT_MAX) && INT_MAX <= 32767
/** @brief Internal error flag bit for 16-bit int targets. */
#define _az_ERROR_FLAG 0x8000U

/**
 * @brief Creates an int error value.
 *
 * @param[in] facility The facility code for the error.
 * @param[in] code The specific error code.
 * @return An int representing the error.
 */
#define _az_RESULT_MAKE_ERROR(facility, code)                                  \
  ((int)((unsigned int)_az_ERROR_FLAG |                                        \
         (((unsigned int)(facility) & 0x7FU) << 8U) |                          \
         ((unsigned int)(code) & 0xFFU)))

/**
 * @brief Creates an int success value.
 *
 * @param[in] facility The facility code for the success.
 * @param[in] code The specific success code.
 * @return An int representing the success.
 */
#define _az_RESULT_MAKE_SUCCESS(facility, code)                                \
  ((int)((((unsigned int)(facility) & 0x7FU) << 8U) |                          \
         ((unsigned int)(code) & 0xFFU)))
#else
/** @brief Internal error flag bit for 32/64-bit int targets. */
#define _az_ERROR_FLAG 0x80000000UL

/**
 * @brief Creates an int error value.
 *
 * @param[in] facility The facility code for the error.
 * @param[in] code The specific error code.
 * @return An int representing the error.
 */
#define _az_RESULT_MAKE_ERROR(facility, code)                                  \
  ((int)((uint32_t)_az_ERROR_FLAG | ((uint32_t)(facility) << 16U) |            \
         (uint32_t)(code)))

/**
 * @brief Creates an int success value.
 *
 * @param[in] facility The facility code for the success.
 * @param[in] code The specific success code.
 * @return An int representing the success.
 */
#define _az_RESULT_MAKE_SUCCESS(facility, code)                                \
  ((int)(((uint32_t)(facility) << 16U) | (uint32_t)(code)))
#endif

/**
 * @brief The type represents the various int success and error
 * conditions specific to SDK Core.
 */
enum az_result_core {
  /* === Core: Success results ==== */
  /** @brief Success. */
  AZ_OK = 0,

  /* === Core: Error results === */
  /** @brief A context was canceled, and a function had to return before result
   * was ready. */
  AZ_ERROR_CANCELED = 125,

  /** @brief Input argument does not comply with the expected range of values.
   */
  AZ_ERROR_ARG = 22,

  /** @brief The destination size is too small for the operation. */
  AZ_ERROR_NOT_ENOUGH_SPACE = 28,

  /** @brief Requested functionality is not implemented. */
  AZ_ERROR_NOT_IMPLEMENTED = 38,

  /** @brief Requested item was not found. */
  AZ_ERROR_ITEM_NOT_FOUND = 2,

  /** @brief Input can't be successfully parsed. */
  AZ_ERROR_UNEXPECTED_CHAR = 84,

  /** @brief Unexpected end of the input data. */
  AZ_ERROR_UNEXPECTED_END = 61,

  /** @brief Not supported. */
  AZ_ERROR_NOT_SUPPORTED = 95,

  /** @brief An external dependency required to perform the operation was not
   * provided. */
  AZ_ERROR_DEPENDENCY_NOT_PROVIDED =
      _az_RESULT_MAKE_ERROR(_az_FACILITY_CORE, 8),

  /* === Platform === */
  /** @brief Dynamic memory allocation request was not successful. */
  AZ_ERROR_OUT_OF_MEMORY = 12,

  /* === JSON error codes === */
  /** @brief The kind of the token being read is not compatible with the
   * expected type of the value. */
  AZ_ERROR_JSON_INVALID_STATE =
      _az_RESULT_MAKE_ERROR(_az_FACILITY_CORE_JSON, 1),

  /** @brief The JSON depth is too large. */
  AZ_ERROR_JSON_NESTING_OVERFLOW =
      _az_RESULT_MAKE_ERROR(_az_FACILITY_CORE_JSON, 2),

  /** @brief No more JSON text left to process. */
  AZ_ERROR_JSON_READER_DONE = _az_RESULT_MAKE_ERROR(_az_FACILITY_CORE_JSON, 3),

  /* === HTTP error codes === */
  /** @brief The http response instance is in an invalid state. */
  AZ_ERROR_HTTP_INVALID_STATE =
      _az_RESULT_MAKE_ERROR(_az_FACILITY_CORE_HTTP, 1),

  /** @brief HTTP pipeline is malformed. */
  AZ_ERROR_HTTP_PIPELINE_INVALID_POLICY =
      _az_RESULT_MAKE_ERROR(_az_FACILITY_CORE_HTTP, 2),

  /** @brief Unknown HTTP method verb. */
  AZ_ERROR_HTTP_INVALID_METHOD_VERB =
      _az_RESULT_MAKE_ERROR(_az_FACILITY_CORE_HTTP, 3),

  /** @brief Authentication failed. */
  AZ_ERROR_HTTP_AUTHENTICATION_FAILED =
      _az_RESULT_MAKE_ERROR(_az_FACILITY_CORE_HTTP, 4),

  /** @brief HTTP response overflow. */
  AZ_ERROR_HTTP_RESPONSE_OVERFLOW =
      _az_RESULT_MAKE_ERROR(_az_FACILITY_CORE_HTTP, 5),

  /** @brief Couldn't resolve host. */
  AZ_ERROR_HTTP_RESPONSE_COULDNT_RESOLVE_HOST =
      _az_RESULT_MAKE_ERROR(_az_FACILITY_CORE_HTTP, 6),

  /** @brief Error while parsing HTTP response header. */
  AZ_ERROR_HTTP_CORRUPT_RESPONSE_HEADER =
      _az_RESULT_MAKE_ERROR(_az_FACILITY_CORE_HTTP, 7),

  /** @brief There are no more headers within the HTTP response payload. */
  AZ_ERROR_HTTP_END_OF_HEADERS =
      _az_RESULT_MAKE_ERROR(_az_FACILITY_CORE_HTTP, 8),

  /* === HTTP Adapter error codes === */
  /** @brief Generic error in the HTTP transport adapter implementation. */
  AZ_ERROR_HTTP_ADAPTER = _az_RESULT_MAKE_ERROR(_az_FACILITY_CORE_HTTP, 9)
};

/**
 * @brief Checks whether the \p result provided indicates a failure.
 *
 * @param[in] result Result value to check for failure.
 *
 * @return `true` if the operation that returned this \p result failed,
 * otherwise return `false`.
 */
AZ_NODISCARD AZ_INLINE bool az_result_failed(int result) { return result != 0; }

/**
 * @brief Checks whether the \p result provided indicates a success.
 *
 * @param[in] result Result value to check for success.
 *
 * @return `true` if the operation that returned this \p result was successful,
 * otherwise return `false`.
 */
AZ_UNUSED AZ_NODISCARD AZ_INLINE bool az_result_succeeded(int result) {
  return result == 0;
}

/*#include <azure/core/_az_cfg_suffix.h>*/

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* C_STR_SPAN_RESULT_H */
