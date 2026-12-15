/* Copyright (c) Microsoft Corporation. All rights reserved.
 * SPDX-License-Identifier: MIT */

/**
 * @file
 *
 * @brief Internal helper functions for hexadecimal conversions.
 */

#ifndef C_STR_SPAN_HEX_PRIVATE_H
#define C_STR_SPAN_HEX_PRIVATE_H

/* clang-format off */
#if defined(_MSC_VER) && _MSC_VER < 1600
#include "c_str_span_stdint.h"
#else
#include <stdint.h>
#endif /* defined(_MSC_VER) && _MSC_VER < 1600 */

#include "c_str_span_stdbool.h"

#include "c_str_span_types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/*#include <azure/core/_az_cfg_prefix.h>*/

enum { _az_HEX_LOWER_OFFSET = 'a' - 10, _az_HEX_UPPER_OFFSET = 'A' - 10 };

/**
 * @brief Converts a number [0..15] into uppercase hexadecimal digit character
 * (base16).
 *
 * @param[in] number Value in the range [0..15] to convert.
 * @return Uppercase ASCII hexadecimal character (`'0'`..`'9'` or `'A'`..`'F'`).
 */
AZ_NODISCARD AZ_INLINE uint8_t _az_number_to_upper_hex(uint8_t number) {
  /* The 10 is one more than the last non-alphabetic digit of the hex values
   * (0-9, A-F). */
  /* Every value under 10 is a single digit, whereas values 10 and above are hex
   * letters. */

  /* NOLINTNEXTLINE(readability-magic-numbers,
   * cppcoreguidelines-avoid-magic-numbers) */
  return (uint8_t)(number + (number < 10 ? '0' : _az_HEX_UPPER_OFFSET));
}

/*#include <azure/core/_az_cfg_suffix.h>*/

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* !C_STR_SPAN_HEX_PRIVATE_H */
