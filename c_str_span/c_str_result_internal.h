/* Copyright (c) Microsoft Corporation. All rights reserved.
 * SPDX-License-Identifier: MIT */

/**
 * @file
 *
 * @brief Definition of az_result related internal helper functions.
 *
 * @note You MUST NOT use any symbols (macros, functions, structures, enums,
 * etc.) prefixed with an underscore ('_') directly in your application code.
 * These symbols are part of Azure SDK's internal implementation; we do not
 * document these symbols and they are subject to change in future versions of
 * the SDK which would break your code.
 */

#ifndef C_STR_SPAN_RESULT_INTERNAL_H
#define C_STR_SPAN_RESULT_INTERNAL_H

/* clang-format off */
#include "c_str_span_log.h"
#if defined(_MSC_VER) && _MSC_VER < 1600
#include "c_str_span_stdint.h"
#else
#include <stdint.h>
#endif /* defined(_MSC_VER) && _MSC_VER < 1600 */

#include <stdio.h>
#include <string.h>

#include "c_str_span_stdbool.h"
#include "c_str_result.h"
#include "c_str_span.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/*#include <azure/core/_az_cfg_prefix.h>*/

/**
 * @brief Logs an error result code via #LOG_DEBUG and propagates logging
 * failures into \p rc.
 *
 * @param[in,out] rc Lvalue holding a non-OK `enum az_result_core` status.
 */
#define _az_LOG_ERROR(rc)                                                      \
  do {                                                                         \
    char err_buf[256];                                                         \
    enum az_result_core log_rc;                                                \
    err_buf[0] = '\0';                                                         \
    log_rc = LOG_DEBUG("Error %d: %s\n", (rc),                                 \
                       C_STR_SPAN_STRERROR((rc), err_buf, sizeof(err_buf)));   \
    if (log_rc != AZ_OK) {                                                     \
      (rc) = log_rc;                                                           \
    }                                                                          \
  } while ((void)0, 0)

/**
 * @brief Logs a non-OK result code via #LOG_DEBUG and propagates logging
 * failures into \p rc.
 *
 * @param[in,out] rc Lvalue holding the current `enum az_result_core` status.
 */
#define _az_LOG_IF_FAILED(rc)                                                  \
  do {                                                                         \
    if ((rc) != AZ_OK) {                                                       \
      _az_LOG_ERROR(rc);                                                       \
    }                                                                          \
  } while ((void)0, 0)

/**
 * @brief Convenience macro to jump to `cleanup` if an operation failed.
 *
 * @param[in] exp Expression returning `enum az_result_core`.
 */
#define _az_CLEANUP_IF_FAILED(exp)                                             \
  do {                                                                         \
    rc = (exp);                                                                \
    if (rc != AZ_OK) {                                                         \
      goto cleanup;                                                            \
    }                                                                          \
  } while ((void)0, 0)

/**
 * @brief Convenience macro to jump to `cleanup` if the provided span is not of
 * the expected, required size.
 *
 * @param[in] span The #az_span to check.
 * @param[in] required_size Minimum required size in bytes.
 */
#define _az_CLEANUP_IF_NOT_ENOUGH_SIZE(span, required_size)                    \
  do {                                                                         \
    if (az_span_size(span) < (size_t)(required_size)) {                        \
      rc = AZ_ERROR_NOT_ENOUGH_SPACE;                                          \
      goto cleanup;                                                            \
    }                                                                          \
  } while ((void)0, 0)

/**
 * @brief Convenience macro to return if an operation failed.
 *
 * @warning Do not use in functions managing resources, destination buffers, or
 * out-parameters requiring rollback; use #_az_CLEANUP_IF_FAILED with a
 * `cleanup:` label instead.
 *
 * @param[in] exp Expression returning `enum az_result_core`.
 */
#define _az_RETURN_IF_FAILED(exp)                                              \
  do {                                                                         \
    rc = (exp);                                                                \
    if (rc != AZ_OK) {                                                         \
      _az_LOG_ERROR(rc);                                                       \
      return rc;                                                               \
    }                                                                          \
  } while ((void)0, 0)

/**
 * @brief Convenience macro to return if the provided span is not of the
 * expected, required size.
 *
 * @warning Do not use in functions managing resources, destination buffers, or
 * out-parameters requiring rollback; use #_az_CLEANUP_IF_NOT_ENOUGH_SIZE with a
 * `cleanup:` label instead.
 *
 * @param[in] span The #az_span to check.
 * @param[in] required_size Minimum required size in bytes.
 */
#define _az_RETURN_IF_NOT_ENOUGH_SIZE(span, required_size)                     \
  do {                                                                         \
    if (az_span_size(span) < (size_t)(required_size)) {                        \
      rc = AZ_ERROR_NOT_ENOUGH_SPACE;                                          \
      _az_LOG_ERROR(rc);                                                       \
      return rc;                                                               \
    }                                                                          \
  } while ((void)0, 0)

/*#include <azure/core/_az_cfg_suffix.h>*/

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* !C_STR_SPAN_RESULT_INTERNAL_H */
