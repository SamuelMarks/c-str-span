/**
 * @file
 *
 * @brief Definition of types and macros used across the c_str_span library.
 */

#ifndef C_STR_SPAN_TYPES_H
#define C_STR_SPAN_TYPES_H

/* clang-format off */
#if defined(_MSC_VER) && _MSC_VER < 1600
#include "c_str_span_stdint.h"
#else
#if !defined(_MSC_VER) || _MSC_VER >= 1800
#if defined(__cplusplus) && !defined(__STDC_FORMAT_MACROS)
#define __STDC_FORMAT_MACROS 1
#endif
#include <inttypes.h>
#endif
#include <stdint.h>
#endif /* defined(_MSC_VER) && _MSC_VER < 1600 */

#include "c_str_span_stdbool.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/* Copyright (c) Microsoft Corporation. All rights reserved.
 * SPDX-License-Identifier: MIT */

/**
 * @brief Enforce that the return value is handled (only applicable on supported
 * compilers).
 */
#if defined(_MSC_VER)
/** @brief Unused attribute macro. */
#define AZ_UNUSED
#if _MSC_VER >= 1700
/** @brief Required to use return value. */
#define AZ_NODISCARD _Check_return_
#else
/** @brief Required to use return value. */
#define AZ_NODISCARD
#endif
#elif defined(__GNUC__) || defined(__clang__) /* !_MSC_VER */
/** @brief Unused attribute macro. */
#define AZ_UNUSED __attribute__((unused))
/** @brief Required to use return value. */
#define AZ_NODISCARD __attribute__((warn_unused_result))
#else /* !_MSC_VER !__GNUC__ !__clang__ */
/** @brief Unused attribute macro. */
#define AZ_UNUSED
/** @brief Required to use return value. */
#define AZ_NODISCARD
#endif /* _MSC_VER */

/**
 * @brief Inline function.
 */
#ifdef _MSC_VER
#define AZ_INLINE static __forceinline
#elif defined(__WATCOMC__)
#define AZ_INLINE static __inline
#elif defined(__GNUC__) || defined(__clang__) /* !_MSC_VER */
#if defined(__OPTIMIZE__)
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L
#define AZ_INLINE __attribute__((always_inline, unused)) static inline
#else
#define AZ_INLINE __attribute__((always_inline, unused)) static __inline__
#endif
#else
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L
#define AZ_INLINE __attribute__((unused)) static inline
#else
#define AZ_INLINE __attribute__((unused)) static __inline__
#endif
#endif
#else /* !_MSC_VER !__WATCOMC__ !__GNUC__ !__clang__ */
#define AZ_INLINE static
#endif /* _MSC_VER */

#if defined(__GNUC__) || defined(__clang__)
/** @brief Compiler extension marker for ISO C90 pedantic mode. */
#define C_STR_SPAN_EXTENSION __extension__
#else
/** @brief Compiler extension marker for ISO C90 pedantic mode. */
#define C_STR_SPAN_EXTENSION
#endif

#if defined(_MSC_VER)
/** @brief Format specifier for int32_t. */
#define C_STR_SPAN_PRId32 "d"
/** @brief Format specifier for uint32_t. */
#define C_STR_SPAN_PRIu32 "u"
/** @brief Format specifier for int64_t. */
#define C_STR_SPAN_PRId64 "I64d"
/** @brief Format specifier for uint64_t. */
#define C_STR_SPAN_PRIu64 "I64u"
/** @brief Format specifier for hex uint64_t. */
#define C_STR_SPAN_PRIx64 "I64x"
/** @brief Cast helper for int64_t printf argument. */
#define C_STR_SPAN_FMT_I64(x) (x)
/** @brief Cast helper for uint64_t printf argument. */
#define C_STR_SPAN_FMT_U64(x) (x)
#elif defined(__LP64__) || defined(_LP64)
/** @brief Format specifier for int32_t. */
#define C_STR_SPAN_PRId32 PRId32
/** @brief Format specifier for uint32_t. */
#define C_STR_SPAN_PRIu32 PRIu32
/** @brief Format specifier for int64_t. */
#define C_STR_SPAN_PRId64 "ld"
/** @brief Format specifier for uint64_t. */
#define C_STR_SPAN_PRIu64 "lu"
/** @brief Format specifier for hex uint64_t. */
#define C_STR_SPAN_PRIx64 "lx"
/** @brief Cast helper for int64_t printf argument. */
#define C_STR_SPAN_FMT_I64(x) ((long)(x))
/** @brief Cast helper for uint64_t printf argument. */
#define C_STR_SPAN_FMT_U64(x) ((unsigned long)(x))
#else
/** @brief Format specifier for int32_t. */
#define C_STR_SPAN_PRId32 PRId32
/** @brief Format specifier for uint32_t. */
#define C_STR_SPAN_PRIu32 PRIu32
/** @brief Format specifier for int64_t. */
#define C_STR_SPAN_PRId64 PRId64
/** @brief Format specifier for uint64_t. */
#define C_STR_SPAN_PRIu64 PRIu64
/** @brief Format specifier for hex uint64_t. */
#define C_STR_SPAN_PRIx64 PRIx64
/** @brief Cast helper for int64_t printf argument. */
#define C_STR_SPAN_FMT_I64(x) (x)
/** @brief Cast helper for uint64_t printf argument. */
#define C_STR_SPAN_FMT_U64(x) (x)
#endif

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* C_STR_SPAN_TYPES_H */
