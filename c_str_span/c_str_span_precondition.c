/**
 * @file
 *
 * @brief Implementation of precondition failure handling.
 */

/* Copyright (c) Microsoft Corporation. All rights reserved.
 * SPDX-License-Identifier: MIT */

/* clang-format off */
#include "c_str_precondition_internal.h"
#include "c_str_span_log.h"
#include <string.h>
#include <stdio.h>
/* clang-format on */

/*#include <azure/core/_az_cfg.h>*/

/**
 * @brief Default precondition failure handler that logs a debug message.
 */
static void az_precondition_failed_default(void) {
  /* By default, when a precondition fails, we log it. */
  if (c_str_span_log_debug("Precondition failed!\n") != AZ_OK) {
    /* Logging failed, but we are already in a failure state */
  }
}

/** @brief Internal doc. */
az_precondition_failed_fn _az_precondition_failed_callback =
    az_precondition_failed_default;

void az_precondition_failed_set_callback(
    az_precondition_failed_fn az_precondition_failed_callback) {
  _az_precondition_failed_callback = az_precondition_failed_callback;
}

/**
 * @brief Returns the currently registered precondition failure callback.
 *
 * @return The active #az_precondition_failed_fn callback.
 */
az_precondition_failed_fn az_precondition_failed_get_callback(void) {
  return _az_precondition_failed_callback;
}

/**
 * @brief Validates that \p span has a valid pointer and size at least \p
 * min_size.
 *
 * @param[in] span The #az_span to validate.
 * @param[in] min_size Minimum required span size in bytes.
 * @param[in] null_is_valid Whether a NULL pointer is valid when size is 0.
 * @return `true` if \p span is valid, `false` otherwise.
 */
bool _az_span_is_valid(az_span span, size_t min_size, bool null_is_valid) {
  uint8_t *const ptr = az_span_ptr(span);
  size_t const span_size = az_span_size(span);

  bool result = false;

  if (null_is_valid) {
    result = (ptr == NULL) ? span_size == 0 : true;
  } else {
    result = (ptr != NULL);
  }

  if (result) {
    result = (span_size <= ((size_t)-1 - (uintptr_t)ptr));
  }

  return result && min_size <= span_size;
}

/**
 * @brief Determines whether two #az_span instances overlap in memory.
 *
 * @param[in] a The first #az_span to check.
 * @param[in] b The second #az_span to check.
 * @return `true` if \p a and \p b overlap, `false` otherwise.
 */
bool _az_span_overlap(az_span a, az_span b) {
  uintptr_t const a_ptr = (uintptr_t)az_span_ptr(a);
  uintptr_t const b_ptr = (uintptr_t)az_span_ptr(b);

  if (a_ptr == 0 || b_ptr == 0) {
    return false;
  }

  return a_ptr <= b_ptr ? (a_ptr + az_span_size(a) > b_ptr)
                        : (b_ptr + az_span_size(b) > a_ptr);
}
