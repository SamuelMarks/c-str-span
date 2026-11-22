/* Copyright (c) Microsoft Corporation. All rights reserved.
 * SPDX-License-Identifier: MIT */

/**
 * @file c_str_precondition_internal.h
 *
 * @brief This header defines the types and functions your application uses
 *        to override the default precondition failure behavior.
 *
 *        Public SDK functions validate the arguments passed to them in an
 * effort to ensure that calling code is passing valid values. The valid value
 * is called a contract precondition. If an SDK function detects a precondition
 *        failure (invalid argument value), then by default, it calls a function
 * that places the calling thread into an infinite sleep state; other threads
 *        continue to run.
 *
 *        To override the default behavior, implement a function matching the
 *        az_precondition_failed_fn function signature and then, in your
 * application's initialization (before calling any Azure SDK function), call
 *        az_precondition_failed_set_callback passing it the address of your
 * function. Now, when any Azure SDK function detects a precondition failure, it
 * will invoke your callback instead. You might override the callback to attach
 * a debugger or perhaps to reboot the device rather than allowing it to
 * continue running with unpredictable behavior.
 *
 *        Also, if you define the AZ_NO_PRECONDITION_CHECKING symbol when
 * compiling the SDK code (or adding option -DPRECONDITIONS=OFF with cmake), all
 * of the Azure SDK precondition checking will be excluding making the binary
 * code smaller and faster. We recommend doing this before you ship your code.
 */

#ifndef C_STR_SPAN_PRECONDITION_INTERNAL_H
#define C_STR_SPAN_PRECONDITION_INTERNAL_H

/* clang-format off */
#if defined(_MSC_VER) && _MSC_VER < 1600
#include "c_str_span_stdint.h"
#else
#include <stdint.h>
#endif /* defined(_MSC_VER) && _MSC_VER < 1600 */

#include <stddef.h>

#include "c_str_span_stdbool.h"
#include "c_str_span.h"
#include "c_str_precondition.h"
#include "c_str_span_export.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/*#include <azure/core/_az_cfg_prefix.h>*/

/**
 * @brief Returns the currently registered precondition failure callback.
 *
 * @return The active #az_precondition_failed_fn callback.
 */
extern C_STR_SPAN_EXPORT az_precondition_failed_fn
az_precondition_failed_get_callback(void);

/* __analysis_assume() tells MSVC's code analysis tool about the assumptions we
 * have, so it doesn't */
/* emit warnings for the statements that we put into _az_PRECONDITION(). */
/* Code analysis starts to fail with this condition some time around
 * version 19.27; but */
/* __analysis_assume() does appear at least as early as version 1920 (The first
 * "Visual Studio */
/* 2019"). So, we do __analysis_assume() for MSVCs starting with 2019. We don't
 * want to go much */
/* earlier without verifying, because if __analysis_assume() is not available on
 * earlier compiler */
/* version, there will be a compilation error. */
/* For more info, see */
/* https://docs.microsoft.com/windows-hardware/drivers/devtest/using-the--analysis-assume-function-to-suppress-false-defects
 */
#if defined(_MSC_VER) && _MSC_VER >= 1920
/** @brief Internal doc. */
#define _az_ANALYSIS_ASSUME(statement) __analysis_assume(statement)
#else
/** @brief Internal doc. */
#define _az_ANALYSIS_ASSUME(statement)
#endif

#ifdef AZ_NO_PRECONDITION_CHECKING
/** @brief Internal doc. */
#define _az_PRECONDITION(condition)
#else
/** @brief Internal doc. */
#define _az_PRECONDITION(condition)                                            \
  do {                                                                         \
    if (!(condition)) {                                                        \
      az_precondition_failed_get_callback()();                                 \
    }                                                                          \
    _az_ANALYSIS_ASSUME(condition);                                            \
  } while ((void)0, 0)
#endif /* AZ_NO_PRECONDITION_CHECKING */

/** @brief Internal doc. */
#define _az_PRECONDITION_RANGE(low, arg, max)                                  \
  _az_PRECONDITION((low) <= (arg) && (arg) <= (max))

/** @brief Internal doc. */
#define _az_PRECONDITION_NOT_NULL(arg) _az_PRECONDITION((arg) != NULL)
/** @brief Internal doc. */
#define _az_PRECONDITION_IS_NULL(arg) _az_PRECONDITION((arg) == NULL)

/**
 * @brief Validates that \p span has a valid pointer and size at least \p
 * min_size.
 *
 * @param[in] span The #az_span to validate.
 * @param[in] min_size Minimum required span size in bytes.
 * @param[in] null_is_valid Whether a NULL pointer is valid when size is 0.
 * @return `true` if \p span is valid, `false` otherwise.
 */
extern C_STR_SPAN_EXPORT AZ_NODISCARD bool
_az_span_is_valid(az_span span, size_t min_size, bool null_is_valid);

/** @brief Internal doc. */
#define _az_PRECONDITION_VALID_SPAN(span, min_size, null_is_valid)             \
  _az_PRECONDITION(_az_span_is_valid(span, min_size, null_is_valid))

/** @brief Internal doc. */
#define _az_span_overlap(a, b)                                                 \
  (az_span_ptr(a) == 0 || az_span_ptr(b) == 0                                  \
       ? false                                                                 \
       : (az_span_ptr(a) <= az_span_ptr(b)                                     \
              ? (az_span_ptr(a) + az_span_size(a) > az_span_ptr(b))            \
              : (az_span_ptr(b) + az_span_size(b) > az_span_ptr(a))))

/** @brief Internal doc. */
#define _az_PRECONDITION_NO_OVERLAP_SPANS(a, b)                                \
  _az_PRECONDITION(!_az_span_overlap(a, b))

/*#include <azure/core/_az_cfg_suffix.h>*/

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* C_STR_SPAN_PRECONDITION_INTERNAL_H */
