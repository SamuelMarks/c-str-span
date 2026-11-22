/**
 * @file
 *
 * @brief Implementation of az_span operations.
 */

/* Copyright (c) Microsoft Corporation. All rights reserved.
 * SPDX-License-Identifier: MIT */

/* clang-format off */
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "c_str_span_log.h"
#include "c_str_hex_private.h"
#include "c_str_precondition_internal.h"
#include "c_str_result.h"
#include "c_str_result_internal.h"
#include "c_str_span.h"
#include "c_str_span_internal.h"
#include "c_str_span_private.h"
/* clang-format on */

/** @brief Internal doc. */
#if defined(__GNUC__) || defined(__clang__)
#if defined(__MINGW_PRINTF_FORMAT)
C_STR_SPAN_EXPORT enum az_result_core c_str_span_log_debug(const char *fmt, ...)
    __attribute__((format(__MINGW_PRINTF_FORMAT, 1, 2)));
#else
C_STR_SPAN_EXPORT enum az_result_core c_str_span_log_debug(const char *fmt, ...)
    __attribute__((format(printf, 1, 2)));
#endif
#endif
C_STR_SPAN_EXPORT enum az_result_core c_str_span_log_debug(const char *fmt,
                                                           ...) {
  enum az_result_core rc = AZ_OK;
#ifdef DEBUG
  va_list args;
  int frc = 0;
  va_start(args, fmt);
#if defined(_MSC_VER)
  frc = fprintf_s(stderr, "[DEBUG] ");
  if (frc < 0) {
    rc = AZ_ERROR_ARG;
  } else {
    frc = vfprintf_s(stderr, fmt, args);
    if (frc < 0) {
      rc = AZ_ERROR_ARG;
    }
  }
#else
  frc = fprintf(stderr, "[DEBUG] ");
  if (frc < 0) {
    rc = AZ_ERROR_ARG;
  } else {
    frc = vfprintf(stderr, fmt, args);
    if (frc < 0) {
      rc = AZ_ERROR_ARG;
    }
  }
#endif
  va_end(args);
#else
  if (fmt == NULL) {
    rc = AZ_ERROR_ARG;
  }
#endif
  return rc;
}

/*#include <azure/core/_az_cfg.h>*/

/**
 * @brief The maximum integer value that can be stored in a double without
 * losing precision (2^53 - 1) An IEEE 64-bit double has 52 bits of mantissa
 */
#define _az_MAX_SAFE_INTEGER ((uint64_t)90071992 * 100000000 + 54740991)

#ifndef AZ_NO_PRECONDITION_CHECKING
/* Note: If you are modifying this function, make sure to modify the inline
 * version in the az_span.h file as well. */
AZ_NODISCARD az_span az_span_create(uint8_t *ptr, size_t size) {
  az_span span;
  /* If ptr is not null, then:
   * size >= 0
   * Otherwise, if ptr is null, then:
   * size == 0 */
  _az_PRECONDITION(ptr != NULL || size == 0);

  span._internal.size = size;
  span._internal.ptr = ptr;
  return span;
}
#endif /* AZ_NO_PRECONDITION_CHECKING */

AZ_NODISCARD az_span az_span_empty(void) {
  az_span span;
  span._internal.size = 0;
  span._internal.ptr = NULL;
  return span;
}

AZ_NODISCARD az_span az_span_create_from_const_u8(const uint8_t *ptr,
                                                  size_t size) {
  az_span span;
  union {
    const uint8_t *c;
    uint8_t *u;
  } conv;

  if (ptr == NULL) {
    return az_span_empty();
  }

  conv.c = ptr;
  span._internal.ptr = conv.u;
  span._internal.size = size;
  return span;
}

AZ_NODISCARD az_span az_span_create_from_str(const char *str) {
  /* Avoid passing in null pointer to strlen to avoid memory access violation.
   */
  if (str == NULL) {
    return az_span_empty();
  }

  return az_span_create_from_str_of_size(str, strlen(str));
}

AZ_NODISCARD az_span az_span_create_from_str_of_size(const char *str,
                                                     size_t size) {
  union {
    const char *c;
    const uint8_t *u;
  } conv;

  if (str == NULL) {
    return az_span_empty();
  }

  conv.c = str;
  return az_span_create_from_const_u8(conv.u, size);
}

AZ_NODISCARD az_span az_span_slice(az_span span, size_t start_index,
                                   size_t end_index) {
  _az_PRECONDITION_VALID_SPAN(span, 0, true);

  /* The following set of preconditions validate that:
   * 0 <= end_index <= span.size
   * And
   * 0 <= start_index <= end_index */
  _az_PRECONDITION(end_index <= az_span_size(span));
  _az_PRECONDITION(start_index <= end_index);

  return az_span_create(az_span_ptr(span) + start_index,
                        end_index - start_index);
}

AZ_NODISCARD az_span az_span_slice_to_end(az_span span, size_t start_index) {
  return az_span_slice(span, start_index, az_span_size(span));
}

/** @brief Internal doc. */
AZ_NODISCARD AZ_INLINE uint8_t _az_tolower(uint8_t value) {
  /* This is equivalent to the following but with fewer conditions.
   * return 'A' <= value && value <= 'Z' ? value + AZ_ASCII_LOWER_DIF : value;
   */
  if ((uint8_t)(int8_t)(value - 'A') <= ('Z' - 'A')) {
    value =
        (uint8_t)((uint32_t)(value + _az_ASCII_LOWER_DIF) & (uint8_t)UINT8_MAX);
  }
  return value;
}

AZ_NODISCARD bool az_span_is_content_equal_ignoring_case(az_span span1,
                                                         az_span span2) {
  size_t const size = az_span_size(span1);
  if (size != az_span_size(span2)) {
    return false;
  }
  {
    size_t i;
    for (i = 0; i < size; ++i) {
      if (_az_tolower(az_span_ptr(span1)[i]) !=
          _az_tolower(az_span_ptr(span2)[i])) {
        return false;
      }
    }
  }
  return true;
}

AZ_NODISCARD enum az_result_core az_span_atou64(az_span source,
                                                uint64_t *out_number) {
  enum az_result_core rc = AZ_OK;

  _az_PRECONDITION_VALID_SPAN(source, 0, true);
  _az_PRECONDITION_NOT_NULL(out_number);

  {
    size_t const span_size = az_span_size(source);

    if (span_size < 1) {
      rc = AZ_ERROR_UNEXPECTED_CHAR;
      {
        char err_buf[256];
        enum az_result_core log_rc;
        err_buf[0] = '\0';
        log_rc = LOG_DEBUG("Error %d: %s\n", rc,
                           C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
        if (log_rc != AZ_OK) {
          rc = log_rc;
        }
      }
      return rc;
    }

    {
      /* If the first character is not a digit or an optional + sign, return
       * error. */
      size_t starting_index = 0;
      uint8_t *source_ptr = az_span_ptr(source);
      uint8_t next_byte = source_ptr[0];

      if (!isdigit(next_byte)) {
        /* There must be another byte after a sign.
         * The loop below checks that it must be a digit. */
        if (next_byte != '+' || span_size < 2) {
          rc = AZ_ERROR_UNEXPECTED_CHAR;
          {
            char err_buf[256];
            enum az_result_core log_rc;
            err_buf[0] = '\0';
            log_rc =
                LOG_DEBUG("Error %d: %s\n", rc,
                          C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
            if (log_rc != AZ_OK) {
              rc = log_rc;
            }
          }
          return rc;
        }
        starting_index++;
      }

      {
        uint64_t value = 0;
        size_t i;
        for (i = starting_index; i < span_size; ++i) {
          next_byte = source_ptr[i];
          if (!isdigit(next_byte)) {
            rc = AZ_ERROR_UNEXPECTED_CHAR;
            {
              char err_buf[256];
              enum az_result_core log_rc;
              err_buf[0] = '\0';
              log_rc =
                  LOG_DEBUG("Error %d: %s\n", rc,
                            C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
              if (log_rc != AZ_OK) {
                rc = log_rc;
              }
            }
            return rc;
          }
          {
            uint64_t const d = (uint64_t)next_byte - '0';

            /* Check whether the next digit will cause an integer overflow.
             * Before actually doing the math below, this is checking whether
             * value * 10 + d > (~((uint64_t)0)). */
            if (((~((uint64_t)0)) - d) / _az_NUMBER_OF_DECIMAL_VALUES < value) {
              rc = AZ_ERROR_UNEXPECTED_CHAR;
              {
                char err_buf[256];
                enum az_result_core log_rc;
                err_buf[0] = '\0';
                log_rc = LOG_DEBUG(
                    "Error %d: %s\n", rc,
                    C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
                if (log_rc != AZ_OK) {
                  rc = log_rc;
                }
              }
              return rc;
            }

            value = value * _az_NUMBER_OF_DECIMAL_VALUES + d;
          }
        }

        *out_number = value;
      }
    }
  }
  return AZ_OK;
}

AZ_NODISCARD enum az_result_core az_span_atou32(az_span source,
                                                uint32_t *out_number) {
  enum az_result_core rc = AZ_OK;

  _az_PRECONDITION_VALID_SPAN(source, 0, true);
  _az_PRECONDITION_NOT_NULL(out_number);

  {
    size_t const span_size = az_span_size(source);

    if (span_size < 1) {
      rc = AZ_ERROR_UNEXPECTED_CHAR;
      {
        char err_buf[256];
        enum az_result_core log_rc;
        err_buf[0] = '\0';
        log_rc = LOG_DEBUG("Error %d: %s\n", rc,
                           C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
        if (log_rc != AZ_OK) {
          rc = log_rc;
        }
      }
      return rc;
    }

    {
      /* If the first character is not a digit or an optional + sign, return
       * error. */
      size_t starting_index = 0;
      uint8_t *source_ptr = az_span_ptr(source);
      uint8_t next_byte = source_ptr[0];

      if (!isdigit(next_byte)) {
        /* There must be another byte after a sign.
         * The loop below checks that it must be a digit. */
        if (next_byte != '+' || span_size < 2) {
          rc = AZ_ERROR_UNEXPECTED_CHAR;
          {
            char err_buf[256];
            enum az_result_core log_rc;
            err_buf[0] = '\0';
            log_rc =
                LOG_DEBUG("Error %d: %s\n", rc,
                          C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
            if (log_rc != AZ_OK) {
              rc = log_rc;
            }
          }
          return rc;
        }
        starting_index++;
      }

      {
        uint32_t value = 0;
        size_t i;
        for (i = starting_index; i < span_size; ++i) {
          next_byte = source_ptr[i];
          if (!isdigit(next_byte)) {
            rc = AZ_ERROR_UNEXPECTED_CHAR;
            {
              char err_buf[256];
              enum az_result_core log_rc;
              err_buf[0] = '\0';
              log_rc =
                  LOG_DEBUG("Error %d: %s\n", rc,
                            C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
              if (log_rc != AZ_OK) {
                rc = log_rc;
              }
            }
            return rc;
          }
          {
            uint32_t const d = (uint32_t)next_byte - '0';

            /* Check whether the next digit will cause an integer overflow.
             * Before actually doing the math below, this is checking whether
             * value * 10 + d > UINT32_MAX. */
            if ((UINT32_MAX - d) / _az_NUMBER_OF_DECIMAL_VALUES < value) {
              rc = AZ_ERROR_UNEXPECTED_CHAR;
              {
                char err_buf[256];
                enum az_result_core log_rc;
                err_buf[0] = '\0';
                log_rc = LOG_DEBUG(
                    "Error %d: %s\n", rc,
                    C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
                if (log_rc != AZ_OK) {
                  rc = log_rc;
                }
              }
              return rc;
            }

            value = value * _az_NUMBER_OF_DECIMAL_VALUES + d;
          }
        }

        *out_number = value;
      }
    }
  }
  return AZ_OK;
}

AZ_NODISCARD enum az_result_core az_span_atoi64(az_span source,
                                                int64_t *out_number) {
  enum az_result_core rc = AZ_OK;

  _az_PRECONDITION_VALID_SPAN(source, 0, true);
  _az_PRECONDITION_NOT_NULL(out_number);

  {
    size_t const span_size = az_span_size(source);

    if (span_size < 1) {
      rc = AZ_ERROR_UNEXPECTED_CHAR;
      {
        char err_buf[256];
        enum az_result_core log_rc;
        err_buf[0] = '\0';
        log_rc = LOG_DEBUG("Error %d: %s\n", rc,
                           C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
        if (log_rc != AZ_OK) {
          rc = log_rc;
        }
      }
      return rc;
    }

    { /* If the first character is not a digit, - sign, or an optional + sign,
         return error. */
      size_t starting_index = 0;
      uint8_t *source_ptr = az_span_ptr(source);
      uint8_t next_byte = source_ptr[0];
      int64_t sign = 1;

      if (!isdigit(next_byte)) {
        /* There must be another byte after a sign.
         * The loop below checks that it must be a digit. */
        if (next_byte != '+') {
          if (next_byte != '-') {
            rc = AZ_ERROR_UNEXPECTED_CHAR;
            {
              char err_buf[256];
              enum az_result_core log_rc;
              err_buf[0] = '\0';
              log_rc =
                  LOG_DEBUG("Error %d: %s\n", rc,
                            C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
              if (log_rc != AZ_OK) {
                rc = log_rc;
              }
            }
            return rc;
          }
          sign = -1;
        }
        if (span_size < 2) {
          rc = AZ_ERROR_UNEXPECTED_CHAR;
          {
            char err_buf[256];
            enum az_result_core log_rc;
            err_buf[0] = '\0';
            log_rc =
                LOG_DEBUG("Error %d: %s\n", rc,
                          C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
            if (log_rc != AZ_OK) {
              rc = log_rc;
            }
          }
          return rc;
        }
        starting_index++;
      }

      { /* if sign < 0, (-1 * sign + 1) / 2 = 1
         * else, (-1 * sign + 1) / 2 = 0
         * This is necessary to correctly account for the fact that the absolute
         * value of INT64_MIN is 1 more than than the absolute value of
         * ((int64_t)(~((uint64_t)0) >> 1)). */
        uint64_t sign_factor = (uint64_t)(-1 * sign + 1) / 2;

        {
          /* Using unsigned int while parsing to account for potential overflow.
           */
          uint64_t value = 0;
          size_t i;
          for (i = starting_index; i < span_size; ++i) {
            next_byte = source_ptr[i];
            if (!isdigit(next_byte)) {
              rc = AZ_ERROR_UNEXPECTED_CHAR;
              {
                char err_buf[256];
                enum az_result_core log_rc;
                err_buf[0] = '\0';
                log_rc = LOG_DEBUG(
                    "Error %d: %s\n", rc,
                    C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
                if (log_rc != AZ_OK) {
                  rc = log_rc;
                }
              }
              return rc;
            }
            {
              uint64_t const d = (uint64_t)next_byte - '0';

              /* Check whether the next digit will cause an integer overflow.
               * Before actually doing the math below, this is checking whether
               * value * 10 + d > ((int64_t)(~((uint64_t)0) >> 1)), or in the
               * case of negative numbers, checking whether value * 10 + d >
               * ((int64_t)(~((uint64_t)0) >> 1)) + 1. */
              if ((uint64_t)(((int64_t)(~((uint64_t)0) >> 1)) - d +
                             sign_factor) /
                      _az_NUMBER_OF_DECIMAL_VALUES <
                  value) {
                rc = AZ_ERROR_UNEXPECTED_CHAR;
                {
                  char err_buf[256];
                  enum az_result_core log_rc;
                  err_buf[0] = '\0';
                  log_rc = LOG_DEBUG(
                      "Error %d: %s\n", rc,
                      C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
                  if (log_rc != AZ_OK) {
                    rc = log_rc;
                  }
                }
                return rc;
              }

              value = value * _az_NUMBER_OF_DECIMAL_VALUES + d;
            }
          }

          *out_number = (int64_t)value * sign;
        }
      }
    }
  }
  return AZ_OK;
}

AZ_NODISCARD enum az_result_core az_span_atoi32(az_span source,
                                                int32_t *out_number) {
  enum az_result_core rc = AZ_OK;

  _az_PRECONDITION_VALID_SPAN(source, 0, true);
  _az_PRECONDITION_NOT_NULL(out_number);

  {
    size_t const span_size = az_span_size(source);

    if (span_size < 1) {
      rc = AZ_ERROR_UNEXPECTED_CHAR;
      {
        char err_buf[256];
        enum az_result_core log_rc;
        err_buf[0] = '\0';
        log_rc = LOG_DEBUG("Error %d: %s\n", rc,
                           C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
        if (log_rc != AZ_OK) {
          rc = log_rc;
        }
      }
      return rc;
    }

    { /* If the first character is not a digit, - sign, or an optional + sign,
         return error. */
      size_t starting_index = 0;
      uint8_t *source_ptr = az_span_ptr(source);
      uint8_t next_byte = source_ptr[0];
      int32_t sign = 1;

      if (!isdigit(next_byte)) {
        /* There must be another byte after a sign.
         * The loop below checks that it must be a digit. */
        if (next_byte != '+') {
          if (next_byte != '-') {
            rc = AZ_ERROR_UNEXPECTED_CHAR;
            {
              char err_buf[256];
              enum az_result_core log_rc;
              err_buf[0] = '\0';
              log_rc =
                  LOG_DEBUG("Error %d: %s\n", rc,
                            C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
              if (log_rc != AZ_OK) {
                rc = log_rc;
              }
            }
            return rc;
          }
          sign = -1;
        }
        if (span_size < 2) {
          rc = AZ_ERROR_UNEXPECTED_CHAR;
          {
            char err_buf[256];
            enum az_result_core log_rc;
            err_buf[0] = '\0';
            log_rc =
                LOG_DEBUG("Error %d: %s\n", rc,
                          C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
            if (log_rc != AZ_OK) {
              rc = log_rc;
            }
          }
          return rc;
        }
        starting_index++;
      }

      { /* if sign < 0, (-1 * sign + 1) / 2 = 1
         * else, (-1 * sign + 1) / 2 = 0
         * This is necessary to correctly account for the fact that the absolute
         * value of INT32_MIN is 1 more than than the absolute value of
         * INT32_MAX. */
        uint32_t sign_factor = (uint32_t)(-1 * sign + 1) / 2;

        /* Using unsigned int while parsing to account for potential overflow.
         */
        uint32_t value = 0;
        size_t i;
        for (i = starting_index; i < span_size; ++i) {
          next_byte = source_ptr[i];
          if (!isdigit(next_byte)) {
            rc = AZ_ERROR_UNEXPECTED_CHAR;
            {
              char err_buf[256];
              enum az_result_core log_rc;
              err_buf[0] = '\0';
              log_rc =
                  LOG_DEBUG("Error %d: %s\n", rc,
                            C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
              if (log_rc != AZ_OK) {
                rc = log_rc;
              }
            }
            return rc;
          }
          {
            uint32_t const d = (uint32_t)next_byte - '0';

            /* Check whether the next digit will cause an integer overflow.
             * Before actually doing the math below, this is checking whether
             * value * 10 + d > INT32_MAX, or in the case of negative numbers,
             * checking whether value * 10 + d > INT32_MAX + 1. */
            if ((uint32_t)(INT32_MAX - d + sign_factor) /
                    _az_NUMBER_OF_DECIMAL_VALUES <
                value) {
              rc = AZ_ERROR_UNEXPECTED_CHAR;
              {
                char err_buf[256];
                enum az_result_core log_rc;
                err_buf[0] = '\0';
                log_rc = LOG_DEBUG(
                    "Error %d: %s\n", rc,
                    C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
                if (log_rc != AZ_OK) {
                  rc = log_rc;
                }
              }
              return rc;
            }

            value = value * _az_NUMBER_OF_DECIMAL_VALUES + d;
          }
        }

        *out_number = (int32_t)value * sign;
      }
    }
  }
  return AZ_OK;
}

static bool _is_valid_start_of_double(uint8_t first_byte) {
  /* ".123", "  123", "nan", or "inf" are considered invalid */
  bool result = isdigit(first_byte) || first_byte == '+' || first_byte == '-';

  return result;
}

AZ_NODISCARD enum az_result_core az_span_atod(az_span source,
                                              double *out_number) {
  enum az_result_core rc = AZ_OK;

  _az_PRECONDITION_VALID_SPAN(source, 0, true);
  _az_PRECONDITION_NOT_NULL(out_number);

  {
    size_t const size = az_span_size(source);
    uint8_t *source_ptr = az_span_ptr(source);
    int n = 0;
    int chars_consumed = 0;

    _az_PRECONDITION(size <= _az_MAX_SIZE_FOR_PARSING_DOUBLE);

    /* This check is necessary to prevent sscanf from reading bytes past the
     * end of the span, when the span might contain whitespace or other
     * invalid bytes at the start. */
    if (size < 1 || !_is_valid_start_of_double(source_ptr[0])) {
      rc = AZ_ERROR_UNEXPECTED_CHAR;
      {
        char err_buf[256];
        enum az_result_core log_rc;
        err_buf[0] = '\0';
        log_rc = LOG_DEBUG("Error %d: %s\n", rc,
                           C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
        if (log_rc != AZ_OK) {
          rc = log_rc;
        }
      }
      return rc;
    }

    {
      char buf[100];
      if (size > 99) {
        return AZ_ERROR_UNEXPECTED_CHAR;
      }
#if defined(_MSC_VER)
      if (memcpy_s(buf, 100, source_ptr, size) != 0) {
        return AZ_ERROR_ARG;
      }
#else
      if (memcpy(buf, source_ptr, size) == NULL) {
        return AZ_ERROR_ARG;
      }
#endif
      buf[size] = '\0';

#if defined(_MSC_VER)
      n = sscanf_s(buf, "%lf%n", out_number, &chars_consumed);
#else
      n = sscanf(buf, "%lf%n", out_number, &chars_consumed);
#endif
    }

    /* Success if the entire source was consumed by sscanf  and it set the
     * out_number argument. */
    return (n == 1 && (size_t)chars_consumed == size &&
            _az_isfinite(*out_number))
               ? AZ_OK
               : AZ_ERROR_UNEXPECTED_CHAR;
  }
}

AZ_NODISCARD enum az_result_core az_span_find(az_span source, az_span target,
                                              size_t *out_index) {
  /* This function implements the Naive string-search algorithm.
   * The rationale to use this algorithm instead of other potentially more
   * performant ones (Rabin-Karp, e.g.) is due to no additional space needed.
   * The logic:
   * 1. The function will look into each position of `source` if it contains the
   * same value as the first position of `target`.
   * 2. If it does, it could be that the next bytes in `source` are a perfect
   * match of the remaining bytes of `target`.
   * 3. Being so, it loops through the remaining bytes of `target` and see if
   * they match exactly the next bytes of `source`.
   * 4. If the loop gets to the end (all bytes of `target` are evaluated), it
   * means `target` indeed occurs in that position of `source`.
   * 5. If the loop gets interrupted before cruising through the entire
   * `target`, the function must go back to step 1. from  the next position in
   * `source`. The loop in 5. gets interrupted if
   *     - a byte in `target` is different than `source`, in the expected
   * corresponding position;
   *     - the loop has reached the end of `source` (and there are still
   * remaining bytes of `target` to be checked).
   */

  size_t const source_size = az_span_size(source);
  size_t const target_size = az_span_size(target);
  if (target_size == 0) {
    *out_index = 0;
    return AZ_OK;
  }

  if (source_size < target_size) {
    return AZ_ERROR_ITEM_NOT_FOUND;
  }

  {
    uint8_t *source_ptr = az_span_ptr(source);
    uint8_t *target_ptr = az_span_ptr(target);

    /* This loop traverses `source` position by position (step 1.) */
    size_t i;
    for (i = 0; i < (source_size - target_size + 1); i++) {
      /* This is the check done in step 1. above. */
      if (source_ptr[i] == target_ptr[0]) {
        /* The condition in step 2. has been satisfied. */
        size_t j = 1;
        /* This is the loop defined in step 3.
         * The loop must be broken if it reaches the ends of `target` (step 3.)
         * OR `source` (step 5.). */
        for (; j < target_size && (i + j) < source_size; j++) {
          /* Condition defined in step 5. */
          if (source_ptr[i + j] != target_ptr[j]) {
            break;
          }
        }

        if (j == target_size) {
          /* All bytes in `target` have been checked and matched the
           * corresponding bytes in `source` (from the start point `i`), so this
           * is indeed an instance of `target` in that position of `source`
           * (step 4.). */

          *out_index = i;
          return AZ_OK;
        }
      }
    }
  }

  /* If the function hasn't returned before, all positions
   * of `source` have been evaluated but `target` could not be found. */
  return AZ_ERROR_ITEM_NOT_FOUND;
}

enum az_result_core az_span_copy(az_span destination, az_span source,
                                 az_span *out_span) {
  enum az_result_core rc = AZ_OK;
  size_t src_size = az_span_size(source);

  _az_PRECONDITION_VALID_SPAN(destination, 0, true);
  _az_PRECONDITION_NOT_NULL(out_span);

  if (src_size == 0) {
    *out_span = destination;
    return AZ_OK;
  }

  { /* Even though the contract of this function is that the destination must be
     * larger than source, cap the data move if the source is too large, to
     * avoid memory corruption. */
    size_t const dest_size = az_span_size(destination);
    if (src_size > dest_size) {
      src_size = dest_size;
      rc = AZ_ERROR_NOT_ENOUGH_SPACE;
    }

    {
      uint8_t *ptr = az_span_ptr(destination);
      /* NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
       */
#if defined(_MSC_VER)
      if (memmove_s((void *)ptr, dest_size, (void const *)az_span_ptr(source),
                    src_size) != 0) {
        return AZ_ERROR_ARG;
      }
#else
      if (memmove((void *)ptr, (void const *)az_span_ptr(source), src_size) ==
          NULL) {
        return AZ_ERROR_ARG;
      }
#endif
    }

    *out_span = az_span_slice_to_end(destination, src_size);
    return rc;
  }
}

enum az_result_core az_span_copy_u8(az_span destination, uint8_t byte,
                                    az_span *out_span) {
  _az_PRECONDITION_VALID_SPAN(destination, 0, true);
  _az_PRECONDITION_NOT_NULL(out_span);

  { /* Even though the contract of the function is that the destination must be
     * at least 1 byte large, no-op if it is empty to avoid memory corruption.
     */
    size_t const dest_size = az_span_size(destination);
    if (dest_size < 1) {
      *out_span = destination;
      return AZ_ERROR_NOT_ENOUGH_SPACE;
    }

    {
      uint8_t *dst_ptr = az_span_ptr(destination);
      dst_ptr[0] = byte;
      *out_span = az_span_create(dst_ptr + 1, dest_size - 1);
      return AZ_OK;
    }
  }
}

enum az_result_core
az_span_to_str(char *destination, size_t destination_max_size, az_span source) {
  _az_PRECONDITION_NOT_NULL(destination);

  if (destination_max_size == 0)
    return AZ_OK;

  /* Implementations of memmove generally do the right thing when number of
   * bytes to move is 0, even if the ptr is null, but given the behavior is
   * documented to be undefined, we disallow it as a precondition. */
  _az_PRECONDITION_VALID_SPAN(source, 0, false);

  {
    size_t size_to_write = az_span_size(source);

    /* Even though the contract of this function is that the
     * destination_max_size must be larger than source to be able to copy all of
     * the source to the char buffer including an extra null terminating
     * character, cap the data move if the source is too large, to avoid memory
     * corruption. */
    if (size_to_write >= destination_max_size) {
      /* Leave enough space for the null terminator. */
      size_to_write = destination_max_size - 1;
    }

    /* NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
     */
#if defined(_MSC_VER)
    if (memmove_s((void *)destination, destination_max_size,
                  (void const *)az_span_ptr(source), size_to_write) != 0) {
      return AZ_ERROR_ARG;
    }
#else
    memmove((void *)destination, (void const *)az_span_ptr(source),
            size_to_write);
#endif
    destination[size_to_write] = 0;
  }
  return AZ_OK;
}

/** @brief Internal doc. */
AZ_INLINE uint8_t _az_decimal_to_ascii(uint8_t d) {
  return (uint8_t)((uint32_t)('0' + d) & (uint8_t)UINT8_MAX);
}

static AZ_NODISCARD enum az_result_core
_az_span_builder_append_uint64(az_span *ref_span, uint64_t n) {
  enum az_result_core rc = AZ_OK;

  if (n == 0) {
    rc = az_span_copy_u8(*ref_span, '0', ref_span);
    if (rc != AZ_OK)
      return rc;
    return AZ_OK;
  }

  {
    uint64_t div = _az_SMALLEST_20_DIGIT_NUMBER;
    uint64_t nn = n;

    while (nn / div == 0) {
      div /= _az_NUMBER_OF_DECIMAL_VALUES;
    }

    while (div > 1) {
      uint8_t value_to_append = _az_decimal_to_ascii((uint8_t)(nn / div));
      rc = az_span_copy_u8(*ref_span, value_to_append, ref_span);
      if (rc != AZ_OK)
        return rc;
      nn %= div;
      div /= _az_NUMBER_OF_DECIMAL_VALUES;
    }
    {
      uint8_t value_to_append = _az_decimal_to_ascii((uint8_t)nn);
      rc = az_span_copy_u8(*ref_span, value_to_append, ref_span);
      if (rc != AZ_OK)
        return rc;
    }
  }
  return AZ_OK;
}

AZ_NODISCARD enum az_result_core
az_span_u64toa(az_span destination, uint64_t source, az_span *out_span) {
  enum az_result_core rc = AZ_OK;
  char buf[32];
  int n;
  az_span src;

  _az_PRECONDITION_VALID_SPAN(destination, 0, true);
  _az_PRECONDITION_NOT_NULL(out_span);

#if defined(_MSC_VER)
  n = sprintf_s(buf, sizeof(buf), "%" C_STR_SPAN_PRIu64,
                C_STR_SPAN_FMT_U64(source));
#else
  n = C_STR_SPAN_EXTENSION sprintf(buf, "%" C_STR_SPAN_PRIu64,
                                   C_STR_SPAN_FMT_U64(source));
#endif

  if (n < 0) {
    return AZ_ERROR_ARG;
  }
  src = az_span_create_from_str(buf);
  rc = az_span_copy(destination, src, out_span);
  return rc;
}

AZ_NODISCARD enum az_result_core
az_span_i64toa(az_span destination, int64_t source, az_span *out_span) {
  enum az_result_core rc = AZ_OK;
  char buf[32];
  int n;
  az_span src;

  _az_PRECONDITION_VALID_SPAN(destination, 0, true);
  _az_PRECONDITION_NOT_NULL(out_span);

#if defined(_MSC_VER)
  n = sprintf_s(buf, sizeof(buf), "%" C_STR_SPAN_PRId64,
                C_STR_SPAN_FMT_I64(source));
#else
  n = C_STR_SPAN_EXTENSION sprintf(buf, "%" C_STR_SPAN_PRId64,
                                   C_STR_SPAN_FMT_I64(source));
#endif

  if (n < 0) {
    return AZ_ERROR_ARG;
  }
  src = az_span_create_from_str(buf);
  rc = az_span_copy(destination, src, out_span);
  return rc;
}

AZ_NODISCARD enum az_result_core
az_span_u32toa(az_span destination, uint32_t source, az_span *out_span) {
  enum az_result_core rc = AZ_OK;
  char buf[32];
  int n;
  az_span src;

  _az_PRECONDITION_VALID_SPAN(destination, 0, true);
  _az_PRECONDITION_NOT_NULL(out_span);

#if defined(_MSC_VER)
  n = sprintf_s(buf, sizeof(buf), "%" C_STR_SPAN_PRIu32, source);
#else
  n = sprintf(buf, "%" C_STR_SPAN_PRIu32, source);
#endif

  if (n < 0) {
    return AZ_ERROR_ARG;
  }
  src = az_span_create_from_str(buf);
  rc = az_span_copy(destination, src, out_span);
  return rc;
}

AZ_NODISCARD enum az_result_core
az_span_i32toa(az_span destination, int32_t source, az_span *out_span) {
  enum az_result_core rc = AZ_OK;
  char buf[32];
  int n;
  az_span src;

  _az_PRECONDITION_VALID_SPAN(destination, 0, true);
  _az_PRECONDITION_NOT_NULL(out_span);

#if defined(_MSC_VER)
  n = sprintf_s(buf, sizeof(buf), "%" C_STR_SPAN_PRId32, source);
#else
  n = sprintf(buf, "%" C_STR_SPAN_PRId32, source);
#endif

  if (n < 0) {
    return AZ_ERROR_ARG;
  }
  src = az_span_create_from_str(buf);
  rc = az_span_copy(destination, src, out_span);
  return rc;
}

AZ_NODISCARD enum az_result_core az_span_dtoa(az_span destination,
                                              double source,
                                              int32_t fractional_digits,
                                              az_span *out_span) {
  enum az_result_core rc = AZ_OK;

  _az_PRECONDITION_VALID_SPAN(destination, 0, true);
  /* Inputs that are either positive or negative infinity, or not a number, are
   * not supported. */
  /* _az_PRECONDITION(_az_isfinite(source)); */
  /* _az_PRECONDITION_RANGE(0, fractional_digits,
                         _az_MAX_SUPPORTED_FRACTIONAL_DIGITS); */
  _az_PRECONDITION_NOT_NULL(out_span);

  *out_span = destination;

  /* The input is either positive or negative infinity, or not a number. */
  if (!_az_isfinite(source)) {
    rc = AZ_ERROR_NOT_SUPPORTED;
    {
      char err_buf[256];
      enum az_result_core log_rc;
      err_buf[0] = '\0';
      log_rc = LOG_DEBUG("Error %d: %s\n", rc,
                         C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
      if (log_rc != AZ_OK) {
        rc = log_rc;
      }
    }
    return rc;
  }

  if (source < 0) {
    rc = az_span_copy_u8(*out_span, '-', out_span);
    if (rc != AZ_OK) {
      char err_buf[256];
      enum az_result_core log_rc;
      err_buf[0] = '\0';
      log_rc = LOG_DEBUG("Error %d: %s\n", rc,
                         C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
      if (log_rc != AZ_OK) {
        rc = log_rc;
      }
      return rc;
    }
    source = -source;
  }

  {
    double integer_part = 0;
    double after_decimal_part = modf(source, &integer_part);

    if (integer_part > _az_MAX_SAFE_INTEGER) {
      rc = AZ_ERROR_NOT_SUPPORTED;
      {
        char err_buf[256];
        enum az_result_core log_rc;
        err_buf[0] = '\0';
        log_rc = LOG_DEBUG("Error %d: %s\n", rc,
                           C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
        if (log_rc != AZ_OK) {
          rc = log_rc;
        }
      }
      return rc;
    }

    /* The double to uint64_t cast should be safe without loss of precision.
     * Append the integer part. */
    rc = _az_span_builder_append_uint64(out_span, (uint64_t)integer_part);
    if (rc != AZ_OK) {
      char err_buf[256];
      enum az_result_core log_rc;
      err_buf[0] = '\0';
      log_rc = LOG_DEBUG("Error %d: %s\n", rc,
                         C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
      if (log_rc != AZ_OK) {
        rc = log_rc;
      }
      return rc;
    }

    /* Only print decimal digits if the user asked for at least one to be
     * printed. Or if the decimal part is non-zero. */
    if (fractional_digits <= 0) {
      return AZ_OK;
    }

    if (after_decimal_part == 0) {
      return AZ_OK;
    }

    /* Clamp the fractional digits to the supported maximum value of 15. */
    if (fractional_digits > _az_MAX_SUPPORTED_FRACTIONAL_DIGITS) {
      fractional_digits = _az_MAX_SUPPORTED_FRACTIONAL_DIGITS;
    }

    {
      int32_t leading_zeros = 0;
      double shifted_fractional = after_decimal_part;
      int32_t d;

      for (d = 0; d < fractional_digits; d++) {
        shifted_fractional *= (double)_az_NUMBER_OF_DECIMAL_VALUES;

        /* Any decimal component that is less than 0.1, when multiplied by 10,
         * will be less than 1, which indicate a leading zero is present after
         * the decimal point. For example, the decimal part could be 0.00, 0.09,
         * 0.00010, etc. */
        if (shifted_fractional < 1) {
          leading_zeros++;
        }
      }

      if (shifted_fractional < 1) {
        return AZ_OK;
      }

      {
        double shifted_fractional_integer_part = 0;
        if (modf(shifted_fractional, &shifted_fractional_integer_part) < 0) {
          return AZ_ERROR_ARG;
        }

        /* Since the maximum allowed fractional_digits is 15, this is guaranteed
         * to be true. */
        _az_ANALYSIS_ASSUME(shifted_fractional_integer_part <=
                            _az_MAX_SAFE_INTEGER);

        { /* The double to uint64_t cast should be safe without loss of
             precision. */
          uint64_t fractional_part = (uint64_t)shifted_fractional_integer_part;

          /* If there is no fractional part (at least within the number of
           * fractional digits the user specified), or if they were all
           * non-significant zeros, don't print the decimal point or any
           * trailing zeros. */

          /* Remove trailing zeros of the fraction part that don't need to be
           * printed since they aren't significant. */
          while (fractional_part % _az_NUMBER_OF_DECIMAL_VALUES == 0) {
            fractional_part /= _az_NUMBER_OF_DECIMAL_VALUES;
          }

          rc = az_span_copy_u8(*out_span, '.', out_span);
          if (rc != AZ_OK)
            return rc;
          {
            int32_t z;
            for (z = 0; z < leading_zeros; z++) {
              rc = az_span_copy_u8(*out_span, '0', out_span);
              if (rc != AZ_OK)
                return rc;
            }
          }

          /* Append the fractional part. */
          return _az_span_builder_append_uint64(out_span, fractional_part);
        }
      }
    }
  }
}

/* TODO: pass az_span by value */
AZ_NODISCARD enum az_result_core _az_is_expected_span(az_span *ref_span,
                                                      az_span expected) {
  enum az_result_core rc = AZ_OK;

  size_t const expected_size = az_span_size(expected);

  /* EOF because ref_span is smaller than the expected span */
  if (expected_size > az_span_size(*ref_span)) {
    rc = AZ_ERROR_UNEXPECTED_END;
    {
      char err_buf[256];
      enum az_result_core log_rc;
      err_buf[0] = '\0';
      log_rc = LOG_DEBUG("Error %d: %s\n", rc,
                         C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
      if (log_rc != AZ_OK) {
        rc = log_rc;
      }
    }
    return rc;
  }

  {
    const az_span actual_span = az_span_slice(*ref_span, 0, expected_size);

    if (!az_span_is_content_equal(actual_span, expected)) {
      rc = AZ_ERROR_UNEXPECTED_CHAR;
      {
        char err_buf[256];
        enum az_result_core log_rc;
        err_buf[0] = '\0';
        log_rc = LOG_DEBUG("Error %d: %s\n", rc,
                           C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
        if (log_rc != AZ_OK) {
          rc = log_rc;
        }
      }
      return rc;
    }
  }
  /* move reader after the expected span (means it was parsed as expected) */
  *ref_span = az_span_slice_to_end(*ref_span, expected_size);

  return AZ_OK;
}

/** @brief Internal doc. */
AZ_NODISCARD AZ_INLINE bool _az_is_whitespace(uint8_t c) {
  switch (c) {
  case ' ':
  case '\t':
  case '\n':
  case '\r':
    return true;
  default:
    return false;
  }
}

/** @brief Internal doc. */
typedef enum { LEFT = 0, RIGHT = 1 } az_span_trim_side;

/* Return a trim az_span. Depending on arg side, function will trim left of
 * right */
AZ_NODISCARD static az_span _az_span_trim_side(az_span source,
                                               az_span_trim_side side) {
  int8_t delta = 1;
  uint8_t *source_ptr = az_span_ptr(source);
  size_t const source_size = az_span_size(source);

  if (side == RIGHT) {
    delta = -1; /* Set `delta` to be decremental for moving ptr */
    source_ptr += source_size - 1; /* Set initial position to the end */
  }

  { /* loop source, just to make sure staying within the size range */
    size_t index = 0;
    for (; index < source_size; index++) {
      if (!_az_is_whitespace(*source_ptr)) {
        break;
      }
      /* update ptr to next position */
      source_ptr += delta;
    }

    /* return the slice depending on side */
    if (side == RIGHT) {
      /* calculate index from right. */
      index = source_size - index;
      return az_span_slice(source, 0, index);
    }

    return az_span_slice_to_end(
        source, index); /* worst case index would be source_size */
  }
}

AZ_NODISCARD az_span _az_span_trim_whitespace_from_start(az_span source) {
  return _az_span_trim_side(source, LEFT);
}

AZ_NODISCARD az_span _az_span_trim_whitespace_from_end(az_span source) {
  return _az_span_trim_side(source, RIGHT);
}

AZ_NODISCARD az_span _az_span_trim_whitespace(az_span source) {
  /* Trim from end after trim from start */
  return _az_span_trim_whitespace_from_end(
      _az_span_trim_whitespace_from_start(source));
}

/* [0-9] */
/** @brief Internal doc. */
AZ_NODISCARD AZ_INLINE bool _az_span_is_byte_digit(uint8_t c) {
  return '0' <= c && c <= '9';
}

/* [A-Za-z] */
/** @brief Internal doc. */
AZ_NODISCARD AZ_INLINE bool _az_span_is_byte_letter(uint8_t c) {
  /* This is equivalent to ('A' <= c && c <= 'Z') || ('a' <= c && c <= 'z') */
  /* This works because upper case and lower case letters are 0x20 away from
   * each other. */
  return ((uint32_t)(c - 'A') & ~(uint32_t)_az_ASCII_SPACE_CHARACTER) <=
         'Z' - 'A';
}

/** @brief Internal doc. */
AZ_NODISCARD AZ_INLINE bool _az_span_url_should_encode(uint8_t c) {
  switch (c) {
  case '-':
  case '_':
  case '.':
  case '~':
    return false;
  default:
    return !(_az_span_is_byte_digit(c) || _az_span_is_byte_letter(c));
  }
}

AZ_NODISCARD enum az_result_core
_az_span_url_encode_calc_length(az_span source, size_t *out_length) {
  size_t const source_size = az_span_size(source);
  _az_PRECONDITION_VALID_SPAN(source, 0, true);
  _az_PRECONDITION_NOT_NULL(out_length);
  /* Trying to calculate the number of bytes to encode more than INT32_MAX / 3
   * might overflow an */
  /* int32 and return an erroneous number back. */
#if !defined(SIZE_MAX) || SIZE_MAX > 0xFFFFU
  _az_PRECONDITION(source_size <= (size_t)(INT32_MAX / 3));
#endif

  {
    uint8_t const *const src_ptr = az_span_ptr(source);

    size_t encoded_length = source_size, i;
    for (i = 0; i < source_size; i++) {
      uint8_t c = src_ptr[i];
      if (_az_span_url_should_encode(c)) {
        /* Adding '%' plus 2 digits (minus 1 as original symbol is counted as 1)
         */
        encoded_length += 2;
      }
    }

    /* If source_size is 0, this will return 0. */
    *out_length = encoded_length;
    return AZ_OK;
  }
}

AZ_NODISCARD enum az_result_core _az_span_url_encode(az_span destination,
                                                     az_span source,
                                                     ptrdiff_t *out_length) {
  enum az_result_core rc = AZ_OK;

  _az_PRECONDITION_NOT_NULL(out_length);
  _az_PRECONDITION_VALID_SPAN(source, 0, true);

  {
    size_t const source_size = az_span_size(source);
    _az_PRECONDITION_VALID_SPAN(destination, 0, true);
    _az_PRECONDITION_NO_OVERLAP_SPANS(destination, source);

    {
      uint8_t *const dest_begin = az_span_ptr(destination);
      uint8_t *const dest_end = dest_begin + az_span_size(destination);

      uint8_t *const src_ptr = az_span_ptr(source);
      uint8_t *dest_ptr = dest_begin;

      size_t i;

      for (i = 0; i < source_size; i++) {
        uint8_t c = src_ptr[i];
        if (!_az_span_url_should_encode(c)) {
          if (dest_ptr >= dest_end) {
            *out_length = 0;
            rc = AZ_ERROR_NOT_ENOUGH_SPACE;
            {
              char err_buf[256];
              enum az_result_core log_rc;
              err_buf[0] = '\0';
              log_rc =
                  LOG_DEBUG("Error %d: %s\n", rc,
                            C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
              if (log_rc != AZ_OK) {
                rc = log_rc;
              }
            }
            return rc;
          }

          *dest_ptr = c;
          ++dest_ptr;
        } else {
          if (dest_ptr >= dest_end - 2) {
            *out_length = 0;
            rc = AZ_ERROR_NOT_ENOUGH_SPACE;
            {
              char err_buf[256];
              enum az_result_core log_rc;
              err_buf[0] = '\0';
              log_rc =
                  LOG_DEBUG("Error %d: %s\n", rc,
                            C_STR_SPAN_STRERROR(rc, err_buf, sizeof(err_buf)));
              if (log_rc != AZ_OK) {
                rc = log_rc;
              }
            }
            return rc;
          }

          dest_ptr[0] = '%';
          dest_ptr[1] = _az_number_to_upper_hex(c >> 4U);
          dest_ptr[2] =
              _az_number_to_upper_hex(c & (uint32_t)_az_LARGEST_HEX_VALUE);
          dest_ptr += 3;
        }
      }

      *out_length = (ptrdiff_t)(dest_ptr - dest_begin);
    }
  }
  return AZ_OK;
}

enum az_result_core _az_span_token(az_span source, az_span delimiter,
                                   az_span *out_remainder, size_t *out_index,
                                   az_span *out_token) {
  enum az_result_core rc;
  _az_PRECONDITION_VALID_SPAN(source, 0, true);
  _az_PRECONDITION_VALID_SPAN(delimiter, 1, false);
  _az_PRECONDITION_NOT_NULL(out_remainder);
  _az_PRECONDITION_NOT_NULL(out_token);

  rc = az_span_find(source, delimiter, out_index);

  if (rc == AZ_OK) {
    *out_remainder = az_span_slice(source, *out_index + az_span_size(delimiter),
                                   az_span_size(source));

    *out_token = az_span_slice(source, 0, *out_index);
    return AZ_OK;
  }

  out_remainder->_internal.size = 0;
  out_remainder->_internal.ptr = NULL;
  *out_index = (size_t)-1;
  *out_token = source;
  return AZ_OK;
}
