/* Copyright (c) Microsoft Corporation. All rights reserved.
 * SPDX-License-Identifier: MIT */

#define STR_HELPER(x) #x
#define STR(x) STR_HELPER(x)

/* clang-format off */
#if defined(_MSC_VER) && _MSC_VER < 1600
#include "c_str_span_stdbool.h"
#include "c_str_span_stdint.h"
#else
#include <stdint.h>
#endif /* defined(_MSC_VER) && _MSC_VER < 1600 */
#include <limits.h>
#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <greatest.h>

#include "c_str_precondition_internal.h"
#include "c_str_span.h"
#include "c_str_span_private.h"
#include "c_str_hex_private.h"
#include "c_str_span_internal.h"
#include "c_str_span_log.h"
#include "c_str_span_printf.h"
#include "test_az_span.h"
/* clang-format on */

#if defined(_WIN32) || defined(__WIN32__) || defined(__WINDOWS__)
#ifdef _WIN64
#define FAIL_SIZE_T_VAL (~(size_t)0)
#else
#define FAIL_SIZE_T_VAL UINT_MAX
#endif /* _WIN64 */
#else
#define FAIL_SIZE_T_VAL (~(size_t)0)
#endif /* defined(_WIN32) || defined(__WIN32__) || defined(__WINDOWS__) */

#define TEST_EXPECT_SUCCESS(exp) ASSERT(az_result_succeeded(exp))

TEST test_az_span_getters(void) {

  {
    uint8_t example[] = "example";
    az_span span = AZ_SPAN_FROM_BUFFER(example);
    ASSERT_EQ(8, az_span_size(span));
    ASSERT_EQ((uint8_t *)&example, az_span_ptr(span));
  }
  PASS();
}

TEST az_single_char_ascii_lower_test(void) {
  uint8_t i;

  for (i = 0; i <= SCHAR_MAX; ++i) {
    uint8_t buffer[1];
    buffer[0] = i;
    {
      az_span span = AZ_SPAN_FROM_BUFFER(buffer);

      /* Comparison to itself should return true for all values in the range. */
      ASSERT(az_span_is_content_equal_ignoring_case(span, span));

      /* For ASCII letters, verify that comparing upper and lower case return
       * true. */
      if (i >= 'A' && i <= 'Z') {
        uint8_t lower[1];
        lower[0] = (uint8_t)(i + 32);
        {
          az_span lowerSpan = AZ_SPAN_FROM_BUFFER(lower);
          ASSERT(az_span_is_content_equal_ignoring_case(span, lowerSpan));
          ASSERT(az_span_is_content_equal_ignoring_case(lowerSpan, span));
        }
      } else if (i >= 'a' && i <= 'z') {
        uint8_t upper[1];
        upper[0] = (uint8_t)(i - 32);
        {
          az_span upperSpan = AZ_SPAN_FROM_BUFFER(upper);
          ASSERT(az_span_is_content_equal_ignoring_case(span, upperSpan));
          ASSERT(az_span_is_content_equal_ignoring_case(upperSpan, span));
        }
      } else {
        uint8_t j;
        /* Make sure that no other comparison returns true. */
        for (j = 0; j <= SCHAR_MAX; ++j) {
          uint8_t other[1];
          other[0] = j;
          {
            az_span otherSpan = AZ_SPAN_FROM_BUFFER(other);

            if (i == j) {
              ASSERT(az_span_is_content_equal_ignoring_case(span, otherSpan));
            } else {
              ASSERT(
                  !(az_span_is_content_equal_ignoring_case(span, otherSpan)));
            }
          }
        }
      }
    }
  }
  PASS();
}

TEST az_span_to_lower_test(void) {
  az_span a = AZ_SPAN_FROM_STR("one");
  az_span b = AZ_SPAN_FROM_STR("One");
  az_span c = AZ_SPAN_FROM_STR("ones");
  az_span d = AZ_SPAN_FROM_STR("ona");
  ASSERT(az_span_is_content_equal_ignoring_case(a, b));
  ASSERT(!(az_span_is_content_equal_ignoring_case(a, c)));
  ASSERT(!(az_span_is_content_equal_ignoring_case(a, d)));

  PASS();
}

TEST test_az_span_is_content_equal(void) {
  az_span a = AZ_SPAN_FROM_STR("one");
  az_span b = AZ_SPAN_FROM_STR("One");
  az_span c = AZ_SPAN_FROM_STR("one1");
  az_span d = AZ_SPAN_FROM_STR("done"); /* d contains a */

  ASSERT(!(az_span_is_content_equal(a, b)));
  ASSERT(!(az_span_is_content_equal(b, a)));
  ASSERT(!(az_span_is_content_equal(a, c)));
  ASSERT(!(az_span_is_content_equal(c, a)));
  ASSERT(!(az_span_is_content_equal(a, d)));
  ASSERT(!(az_span_is_content_equal(d, a)));

  ASSERT(az_span_is_content_equal(a, AZ_SPAN_FROM_STR("one")));
  ASSERT(az_span_is_content_equal(a, a));

  /* Comparing subsets */
  ASSERT(az_span_is_content_equal(a, az_span_slice_to_end(d, 1)));
  ASSERT(az_span_is_content_equal(az_span_slice_to_end(d, 1), a));

  /* Comparing empty to non-empty */
  ASSERT(!(az_span_is_content_equal(a, az_span_empty())));
  ASSERT(!(az_span_is_content_equal(az_span_empty(), a)));

  /* Empty spans are equal */
  ASSERT(az_span_is_content_equal(az_span_empty(), az_span_empty()));

  ASSERT(az_span_is_content_equal(az_span_slice_to_end(a, 3), az_span_empty()));
  ASSERT(az_span_is_content_equal(az_span_slice_to_end(a, 3),
                                  az_span_slice_to_end(b, 3)));

  ASSERT(az_span_is_content_equal(AZ_SPAN_FROM_STR(""), AZ_SPAN_FROM_STR("")));
  ASSERT(az_span_is_content_equal(AZ_SPAN_FROM_STR(""), az_span_empty()));
  ASSERT(az_span_is_content_equal(AZ_SPAN_FROM_STR(""),
                                  az_span_slice_to_end(a, 3)));

  PASS();
}

#define az_SPAN_ATOX_RETURN_ERRORS_HELPER_EXCLUDE_DOUBLE(source)               \
  do {                                                                         \
    uint32_t ui32 = 0;                                                         \
    int32_t i32 = 0;                                                           \
    uint64_t ui64 = 0;                                                         \
    int64_t i64 = 0;                                                           \
    ASSERT(az_span_atou32(source, &ui32) == AZ_ERROR_UNEXPECTED_CHAR);         \
    ASSERT(az_span_atoi32(source, &i32) == AZ_ERROR_UNEXPECTED_CHAR);          \
    ASSERT(az_span_atou64(source, &ui64) == AZ_ERROR_UNEXPECTED_CHAR);         \
    ASSERT(az_span_atoi64(source, &i64) == AZ_ERROR_UNEXPECTED_CHAR);          \
  } while ((void)0, 0)

#define AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(source)                              \
  do {                                                                         \
    uint32_t ui32 = 0;                                                         \
    int32_t i32 = 0;                                                           \
    uint64_t ui64 = 0;                                                         \
    int64_t i64 = 0;                                                           \
    double decimal = 0;                                                        \
    ASSERT(az_span_atou32(source, &ui32) == AZ_ERROR_UNEXPECTED_CHAR);         \
    ASSERT(az_span_atoi32(source, &i32) == AZ_ERROR_UNEXPECTED_CHAR);          \
    ASSERT(az_span_atou64(source, &ui64) == AZ_ERROR_UNEXPECTED_CHAR);         \
    ASSERT(az_span_atoi64(source, &i64) == AZ_ERROR_UNEXPECTED_CHAR);          \
    ASSERT(az_span_atod(source, &decimal) == AZ_ERROR_UNEXPECTED_CHAR);        \
  } while ((void)0, 0)

TEST az_span_atox_return_errors(void) {

  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("test"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR(" "));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR(" 1"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("-"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("+"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("--1"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("++1"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("-+"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("+-"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("-0+"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("0-"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("+0-"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("1-"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("123a"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("123,"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("123 "));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("--123"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("-+123"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("+-123"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("  -1-"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("- INFINITY"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("- 0"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("+ 1"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("1.-e3"));
  AZ_SPAN_ATOX_RETURN_ERRORS_HELPER(AZ_SPAN_FROM_STR("1.-e/3"));
  az_SPAN_ATOX_RETURN_ERRORS_HELPER_EXCLUDE_DOUBLE(AZ_SPAN_FROM_STR("1.23"));
  az_SPAN_ATOX_RETURN_ERRORS_HELPER_EXCLUDE_DOUBLE(AZ_SPAN_FROM_STR("-1.23"));
  az_SPAN_ATOX_RETURN_ERRORS_HELPER_EXCLUDE_DOUBLE(AZ_SPAN_FROM_STR("11e2"));
  az_SPAN_ATOX_RETURN_ERRORS_HELPER_EXCLUDE_DOUBLE(AZ_SPAN_FROM_STR("-1.1e+2"));
  az_SPAN_ATOX_RETURN_ERRORS_HELPER_EXCLUDE_DOUBLE(AZ_SPAN_FROM_STR("1.23e3"));
  az_SPAN_ATOX_RETURN_ERRORS_HELPER_EXCLUDE_DOUBLE(
      AZ_SPAN_FROM_STR("99999999999999999999"));
  az_SPAN_ATOX_RETURN_ERRORS_HELPER_EXCLUDE_DOUBLE(
      AZ_SPAN_FROM_STR("999999999999999999999"));
  az_SPAN_ATOX_RETURN_ERRORS_HELPER_EXCLUDE_DOUBLE(
      AZ_SPAN_FROM_STR("18446744073709551616"));
  az_SPAN_ATOX_RETURN_ERRORS_HELPER_EXCLUDE_DOUBLE(
      AZ_SPAN_FROM_STR("-18446744073709551616"));
  PASS();
}

TEST az_span_atou32_test(void) {
  uint32_t value = 0;

  ASSERT_EQ(AZ_OK, az_span_atou32(AZ_SPAN_FROM_STR("0"), &value));
  ASSERT_EQ(0, value);
  ASSERT_EQ(AZ_OK, az_span_atou32(AZ_SPAN_FROM_STR("1024"), &value));
  ASSERT_EQ(1024, value);
  ASSERT_EQ(AZ_OK, az_span_atou32(AZ_SPAN_FROM_STR("+1024"), &value));
  ASSERT_EQ(1024, value);
  ASSERT_EQ(AZ_OK, az_span_atou32(AZ_SPAN_FROM_STR("001024"), &value));
  ASSERT_EQ(1024, value);
  ASSERT_EQ(AZ_OK, az_span_atou32(AZ_SPAN_FROM_STR("2147483647"), &value));
  ASSERT_EQ(2147483647, value);
  ASSERT_EQ(AZ_OK, az_span_atou32(AZ_SPAN_FROM_STR("4294967295"), &value));
  ASSERT_EQ(4294967295U, value);
  ASSERT_EQ(AZ_OK, az_span_atou32(AZ_SPAN_FROM_STR("00004294967295"), &value));
  ASSERT_EQ(4294967295U, value);

  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou32(AZ_SPAN_FROM_STR("-123"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou32(AZ_SPAN_FROM_STR("42949672950"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou32(AZ_SPAN_FROM_STR("-2147483648"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou32(AZ_SPAN_FROM_STR("-4294967295"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou32(AZ_SPAN_FROM_STR("-4294967296"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou32(AZ_SPAN_FROM_STR("4294967296"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou32(AZ_SPAN_FROM_STR("42949672950"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou32(AZ_SPAN_FROM_STR("9223372036854775807"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou32(AZ_SPAN_FROM_STR("9223372036854775808"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou32(AZ_SPAN_FROM_STR("18446744073709551615"), &value));
  PASS();
}

TEST az_span_atoi32_test(void) {
  int32_t value = 0;

  ASSERT_EQ(AZ_OK, az_span_atoi32(AZ_SPAN_FROM_STR("0"), &value));
  ASSERT_EQ(0, value);
  ASSERT_EQ(AZ_OK, az_span_atoi32(AZ_SPAN_FROM_STR("1024"), &value));
  ASSERT_EQ(1024, value);
  ASSERT_EQ(AZ_OK, az_span_atoi32(AZ_SPAN_FROM_STR("+1024"), &value));
  ASSERT_EQ(1024, value);
  ASSERT_EQ(AZ_OK, az_span_atoi32(AZ_SPAN_FROM_STR("-1024"), &value));
  ASSERT_EQ(-1024, value);
  ASSERT_EQ(AZ_OK, az_span_atoi32(AZ_SPAN_FROM_STR("001024"), &value));
  ASSERT_EQ(1024, value);
  ASSERT_EQ(AZ_OK, az_span_atoi32(AZ_SPAN_FROM_STR("2147483647"), &value));
  ASSERT_EQ(2147483647, value);
  ASSERT_EQ(AZ_OK, az_span_atoi32(AZ_SPAN_FROM_STR("-2147483648"), &value));
  ASSERT_EQ(-2147483647 - 1, value);
  ASSERT_EQ(AZ_OK, az_span_atoi32(AZ_SPAN_FROM_STR("-00002147483648"), &value));
  ASSERT_EQ(-2147483647 - 1, value);

  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(AZ_SPAN_FROM_STR("21474836470"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(AZ_SPAN_FROM_STR("2147483648"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(AZ_SPAN_FROM_STR("-2147483649"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(AZ_SPAN_FROM_STR("-4294967295"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(AZ_SPAN_FROM_STR("-4294967296"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(AZ_SPAN_FROM_STR("9223372036854775807"), &value));
  PASS();
}

TEST az_span_atou64_test(void) {
  uint64_t value = 0;

  ASSERT_EQ(AZ_OK, az_span_atou64(AZ_SPAN_FROM_STR("0"), &value));
  ASSERT_EQ(0, value);
  ASSERT_EQ(AZ_OK, az_span_atou64(AZ_SPAN_FROM_STR("1024"), &value));
  ASSERT_EQ(1024, value);
  ASSERT_EQ(AZ_OK, az_span_atou64(AZ_SPAN_FROM_STR("+1024"), &value));
  ASSERT_EQ(1024, value);
  ASSERT_EQ(AZ_OK, az_span_atou64(AZ_SPAN_FROM_STR("001024"), &value));
  ASSERT_EQ(1024, value);
  ASSERT_EQ(AZ_OK, az_span_atou64(AZ_SPAN_FROM_STR("2147483647"), &value));
  ASSERT_EQ(2147483647, value);
  ASSERT_EQ(AZ_OK, az_span_atou64(AZ_SPAN_FROM_STR("4294967295"), &value));
  ASSERT_EQ(4294967295U, value);
  ASSERT_EQ(AZ_OK,
            az_span_atou64(AZ_SPAN_FROM_STR("9223372036854775807"), &value));
  ASSERT_EQ((((uint64_t)0x7FFFFFFF << 32) | 0xFFFFFFFF), value);
  ASSERT_EQ(AZ_OK,
            az_span_atou64(AZ_SPAN_FROM_STR("18446744073709551615"), &value));
  ASSERT_EQ((((uint64_t)0xFFFFFFFF << 32) | 0xFFFFFFFF), value);
  ASSERT_EQ(AZ_OK, az_span_atou64(AZ_SPAN_FROM_STR("000018446744073709551615"),
                                  &value));
  ASSERT_EQ((((uint64_t)0xFFFFFFFF << 32) | 0xFFFFFFFF), value);

  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou64(AZ_SPAN_FROM_STR("-123"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou64(AZ_SPAN_FROM_STR("184467440737095516150"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou64(AZ_SPAN_FROM_STR("18446744073709551616"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou64(AZ_SPAN_FROM_STR("-9223372036854775809"), &value));
  PASS();
}

TEST az_span_atoi64_test(void) {
  int64_t value = 0;

  ASSERT_EQ(AZ_OK, az_span_atoi64(AZ_SPAN_FROM_STR("0"), &value));
  ASSERT_EQ(0, value);
  ASSERT_EQ(AZ_OK, az_span_atoi64(AZ_SPAN_FROM_STR("1024"), &value));
  ASSERT_EQ(1024, value);
  ASSERT_EQ(AZ_OK, az_span_atoi64(AZ_SPAN_FROM_STR("+1024"), &value));
  ASSERT_EQ(1024, value);
  ASSERT_EQ(AZ_OK, az_span_atoi64(AZ_SPAN_FROM_STR("-1024"), &value));
  ASSERT_EQ(-1024, value);
  ASSERT_EQ(AZ_OK, az_span_atoi64(AZ_SPAN_FROM_STR("001024"), &value));
  ASSERT_EQ(1024, value);
  ASSERT_EQ(AZ_OK, az_span_atoi64(AZ_SPAN_FROM_STR("2147483647"), &value));
  ASSERT_EQ(2147483647, value);
  ASSERT_EQ(AZ_OK, az_span_atoi64(AZ_SPAN_FROM_STR("-2147483648"), &value));
  ASSERT_EQ(-2147483647 - 1, value);
  ASSERT_EQ(AZ_OK, az_span_atoi64(AZ_SPAN_FROM_STR("4294967295"), &value));
  ASSERT_EQ(4294967295U, value);
  ASSERT_EQ(AZ_OK, az_span_atoi64(AZ_SPAN_FROM_STR("-4294967296"), &value));
  ASSERT_EQ(-((int64_t)1 << 32), value);
  ASSERT_EQ(AZ_OK,
            az_span_atoi64(AZ_SPAN_FROM_STR("9223372036854775807"), &value));
  ASSERT_EQ((int64_t)(((uint64_t)0x7FFFFFFF << 32) | 0xFFFFFFFF), value);
  ASSERT_EQ(AZ_OK,
            az_span_atoi64(AZ_SPAN_FROM_STR("-9223372036854775808"), &value));
  ASSERT_EQ(-(int64_t)(((uint64_t)0x7FFFFFFF << 32) | 0xFFFFFFFF) - 1, value);
  ASSERT_EQ(AZ_OK, az_span_atoi64(AZ_SPAN_FROM_STR("-00009223372036854775808"),
                                  &value));
  ASSERT_EQ(-(int64_t)(((uint64_t)0x7FFFFFFF << 32) | 0xFFFFFFFF) - 1, value);

  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi64(AZ_SPAN_FROM_STR("92233720368547758070"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi64(AZ_SPAN_FROM_STR("12233720368547758070"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi64(AZ_SPAN_FROM_STR("9223372036854775808"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi64(AZ_SPAN_FROM_STR("18446744073709551615"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi64(AZ_SPAN_FROM_STR("18446744073709551616"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi64(AZ_SPAN_FROM_STR("-9223372036854775809"), &value));
  PASS();
}

#if defined(_MSC_VER) && !defined(__clang__)
#define TEST_AZ_ISFINITE_HELPER(source, expected)                              \
  do {                                                                         \
    double decimal = 0.0;                                                      \
    if (memcpy_s(&decimal, sizeof(decimal), &(source), sizeof(source)) != 0) { \
      return -1;                                                               \
    }                                                                          \
    ASSERT_EQ(expected, _az_isfinite(decimal));                                \
  } while ((void)0, 0)
#else
#define TEST_AZ_ISFINITE_HELPER(source, expected)                              \
  do {                                                                         \
    double decimal = 0.0;                                                      \
    memcpy(&decimal, &(source), sizeof(decimal));                              \
    ASSERT_EQ(expected, _az_isfinite(decimal));                                \
  } while ((void)0, 0)
#endif

TEST test_az_isfinite(void) {
  uint64_t source = 0;

  TEST_AZ_ISFINITE_HELPER(source, true);
  source = 1;
  TEST_AZ_ISFINITE_HELPER(source, true);
  source = (((uint64_t)0x6FFFFFFF << 32) | 0xFFFFFFFF);
  TEST_AZ_ISFINITE_HELPER(source, true);
  source = (((uint64_t)0x7FEFFFFF << 32) | 0xFFFFFFFF);
  TEST_AZ_ISFINITE_HELPER(source, true);

  source = (((uint64_t)0x7FF00000 << 32) | 0x00000000); /* +inf */
  TEST_AZ_ISFINITE_HELPER(source, false);
  source = (((uint64_t)0x7FF00000 << 32) | 0x00000001); /* nan */
  TEST_AZ_ISFINITE_HELPER(source, false);
  source = (((uint64_t)0x7FF7FFFF << 32) | 0xFFFFFFFF); /* nan */
  TEST_AZ_ISFINITE_HELPER(source, false);
  source = (((uint64_t)0x7FF80000 << 32) | 0x00000000); /* nan */
  TEST_AZ_ISFINITE_HELPER(source, false);
  source = (((uint64_t)0x7FFFFFFF << 32) | 0xFFFFFFFF); /* nan */
  TEST_AZ_ISFINITE_HELPER(source, false);

  source = (((uint64_t)0x80000000 << 32) | 0x00000000);
  TEST_AZ_ISFINITE_HELPER(source, true);
  source = (((uint64_t)0xFFEFFFFF << 32) | 0xFFFFFFFF);
  TEST_AZ_ISFINITE_HELPER(source, true);

  source = (((uint64_t)0xFFF00000 << 32) | 0x00000000); /* -inf */
  TEST_AZ_ISFINITE_HELPER(source, false);
  source = (((uint64_t)0xFFF7FFFF << 32) | 0xFFFFFFFF); /* nan */
  TEST_AZ_ISFINITE_HELPER(source, false);
  source = (((uint64_t)0xFFF80000 << 32) | 0x00000000); /* nan */
  TEST_AZ_ISFINITE_HELPER(source, false);
  source = (((uint64_t)0xFFFFFFFF << 32) | 0xFFFFFFFF); /* nan */
  TEST_AZ_ISFINITE_HELPER(source, false);

#if !defined(_MSC_VER) || _MSC_VER >= 1600
  source = (((uint64_t)0xFFFFFFFF << 32) | 0xFFFFFFFF) + 1;
  TEST_AZ_ISFINITE_HELPER(source, true);
#endif /* !defined(_MSC_VER) || _MSC_VER >= 1600 */
  PASS();
}

/* Disable warning for float comparisons, for this particular test */
/* error : comparing floating point with == or != is unsafe[-Werror = float -
 * equal] */

TEST az_span_atod_test(void) {
  double value = 0;

  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("0"), &value));
  ASSERT(value == 0);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1024"), &value));
  ASSERT(value == 1024);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("+1024"), &value));
  ASSERT(value == 1024);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("001024"), &value));
  ASSERT(value == 1024);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-1024"), &value));
  ASSERT(value == -1024);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("2147483647"), &value));
  ASSERT(value == 2147483647);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-2147483648"), &value));
  ASSERT(value == -2147483647 - 1);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("4294967295"), &value));
  ASSERT(value == 4294967295U);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-4294967296"), &value));
  ASSERT(value == -((int64_t)1 << 32));
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR("9223372036854775807"), &value));
  ASSERT(value == 9223372036854775807.0);
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR("-9223372036854775808"), &value));
  ASSERT(value == -9223372036854775808.0);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1.23e3"), &value));
  ASSERT(value == 1.23e3);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("+001.23e3"), &value));
  ASSERT(value == 1.23e3);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1.23"), &value));
  ASSERT(value == 1.23);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-123.456e-78"), &value));
  ASSERT(value == -123.456e-78);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("123.456e+78"), &value));
  ASSERT(value == 123.456e+78);

  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("0"), &value));
  ASSERT(value == 0);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-0"), &value));
  ASSERT(value == 0);

  /* Failure cases to cover branches and ensure out_number is preserved */
  value = 42.5;
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("1.23abc"), &value));
  ASSERT(value == 42.5);
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("abc"), &value));
  ASSERT(value == 42.5);
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("1e400"), &value)); /* Infinity */
  ASSERT(value == 42.5);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("0.0"), &value));
  ASSERT(value == 0);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1"), &value));
  ASSERT(value == 1);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1."), &value));
  ASSERT(value == 1);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1.e3"), &value));
  ASSERT(value == 1000);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-1"), &value));
  ASSERT(value == -1.0);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1.0"), &value));
  ASSERT(value == 1);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-1.0"), &value));
  ASSERT(value == -1.0);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("12345"), &value));
  ASSERT(value == 12345);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-12345"), &value));
  ASSERT(value == -12345);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("123.123"), &value));
  ASSERT(value == 123.123);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("123.1230"), &value));
  ASSERT(value == 123.1230);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("123.0100"), &value));
  ASSERT(value == 123.0100);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("123.01"), &value));
  ASSERT(value == 123.01);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("123.001"), &value));
  ASSERT(value == 123.001);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("0.000000000000001"), &value));
  ASSERT(value == 0.000000000000001);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1.0000000001"), &value));
  ASSERT(value == 1.0000000001);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-1.0000000001"), &value));
  ASSERT(value == -1.0000000001);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("100.001"), &value));
  ASSERT(value == 100.001);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("100.00100"), &value));
  ASSERT(value == 100.00100);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("00100.001"), &value));
  ASSERT(value == 00100.001);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("00100.00100"), &value));
  ASSERT(value == 00100.00100);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("0.001"), &value));
  ASSERT(value == 0.001);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("0.0012"), &value));
  ASSERT(value == 0.0012);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1.2e4"), &value));
  ASSERT(value == 1.2e4);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1.2e-4"), &value));
  ASSERT(value == 1.2e-4);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1.2e+4"), &value));
  ASSERT(value == 1.2e+4);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-1.2e4"), &value));
  ASSERT(value == -1.2e4);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-1.2e-4"), &value));
  ASSERT(value == -1.2e-4);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("0.0001"), &value));
  ASSERT(value == 0.0001);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("0.00102"), &value));
  ASSERT(value == 0.00102);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("0.34567"), &value));
  ASSERT(value == .34567);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("+0.34567"), &value));
  ASSERT(value == .34567);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-0.34567"), &value));
  ASSERT(value == -.34567);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("9876.54321"), &value));
  ASSERT(value == 9876.54321);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-9876.54321"), &value));
  ASSERT(value == -9876.54321);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("987654.321"), &value));
  ASSERT(value == 987654.321);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-987654.321"), &value));
  ASSERT(value == -987654.321);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("987654.0000321"), &value));
  ASSERT(value == 987654.0000321);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("2147483647"), &value));
  ASSERT(value == 2147483647);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("2147483648"), &value));
  ASSERT(value == 2147483648U);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-2147483648"), &value));
  ASSERT(value == -2147483647 - 1);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("4503599627370496"), &value));
  ASSERT(value == 4503599627370496.0);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("9007199254740991"), &value));
  ASSERT(value == 9007199254740991.0);
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR("4503599627370496.2"), &value));
  ASSERT(value == 4503599627370496.2);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1e15"), &value));
  ASSERT(value == 1e15);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-1e15"), &value));
  ASSERT(value == -1e15);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1.8e10"), &value));
  ASSERT(value == 1.8e10);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-1.8e10"), &value));
  ASSERT(value == -1.8e10);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1e-15"), &value));
  ASSERT(value == 1e-15);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1e-10"), &value));
  ASSERT(value == 1e-10);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1e-5"), &value));
  ASSERT(value == 1e-5);
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR("0.1234567890123456"), &value));
  ASSERT(value == 0.1234567890123456);
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR("123456789012345.123456789012340000"),
                         &value));
  ASSERT(value == 123456789012345.123456789012340000);
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR("1000000000000.123456789012340000"),
                         &value));
  ASSERT(value == 1000000000000.123456789012340000);
  ASSERT_EQ(AZ_OK, az_span_atod(
                       AZ_SPAN_FROM_STR("123456789012345.1234567890123400001"),
                       &value));
  ASSERT(value == 123456789012345.1234567890123400001);
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR("1000000000000.1234567890123400001"),
                         &value));
  ASSERT(value == 1000000000000.1234567890123400001);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("12345.123e-15"), &value));
  ASSERT(value == 12345.123e-15);
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR("12345.12300000010e5"), &value));
  ASSERT(value == 12345.12300000010e5);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1e-300"), &value));
  ASSERT(value == 1e-300);

  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("9007199254740992"), &value));
  ASSERT(value == 9007199254740992.0);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("9007199254740993"), &value));
  ASSERT(value == 9007199254740993.0);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("45035996273704961"), &value));
  ASSERT(value == 45035996273704961.0);
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR("9223372036854775806"), &value));
  ASSERT(value == 9223372036854775806.0);
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR("-9223372036854775806"), &value));
  ASSERT(value == -9223372036854775806.0);
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR("1844674407370955100"), &value));
  ASSERT(value == 1844674407370955100.0);
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR("1.844674407370955e+19"), &value));
  ASSERT(value == 1.844674407370955e+19);
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR("1.8446744073709551e+19"), &value));
  ASSERT(value == 1.8446744073709551e+19);
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR("1.8446744073709552e+19"), &value));
  ASSERT(value == 1.8446744073709552e+19);
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR("18446744073709551615"), &value));
  ASSERT(value == 18446744073709551615.0);
  ASSERT_EQ(AZ_OK,
            az_span_atod(
                AZ_SPAN_FROM_STR("18446744073709551615.18446744073709551615"),
                &value));
  ASSERT(value == 18446744073709551615.18446744073709551615);
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR(
                             "+000018446744073709551615.18446744073709551615"),
                         &value));
  ASSERT(value == 18446744073709551615.18446744073709551615);
  ASSERT_EQ(AZ_OK,
            az_span_atod(AZ_SPAN_FROM_STR(
                             "-000018446744073709551615.18446744073709551615"),
                         &value));
  ASSERT(value == -18446744073709551615.18446744073709551615);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1e16"), &value));
  ASSERT(value == 1e16);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("12345.123e15"), &value));
  ASSERT(value == 12345.123e15);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-12345.123e15"), &value));
  ASSERT(value == -12345.123e15);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1e300"), &value));
  ASSERT(value == 1e300);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-1e300"), &value));
  ASSERT(value == -1e300);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1.7e308"), &value));
  ASSERT(value == 1.7e308);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-1.7e308"), &value));
  ASSERT(value == -1.7e308);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("2.22507e-308"), &value));
  ASSERT(value == 2.22507e-308);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-2.22507e-308"), &value));
  ASSERT(value == -2.22507e-308);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("4.94e-325"), &value));
  ASSERT(value == 0);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("1e-400"), &value));
  ASSERT(value == 0);
  ASSERT_EQ(AZ_OK, az_span_atod(AZ_SPAN_FROM_STR("-1e-400"), &value));
  ASSERT(value == 0);
  PASS();
}

TEST az_span_atod_non_finite_not_allowed(void) {
  double value = 0;

  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("nan"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("-nan"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("+nan"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("inf"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("+inf"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("-inf"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("NAN"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("INF"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("1e500"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("-1e500"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("+INF"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("-INF"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("INFINITY"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("+INFINITY"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("-INFINITY"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("1.8e308"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("-1.8e308"), &value));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("1.8e309"), &value));
  PASS();
}

TEST az_span_ato_number_whitespace_or_invalid_not_allowed(void) {
  int32_t value_i32 = 0;
  uint32_t value_u32 = 0;
  int64_t value_i64 = 0;
  uint64_t value_u64 = 0;
  double value_d = 0;

  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(AZ_SPAN_FROM_STR("   123"), &value_i32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou32(AZ_SPAN_FROM_STR("   123"), &value_u32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi64(AZ_SPAN_FROM_STR("   123"), &value_i64));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou64(AZ_SPAN_FROM_STR("   123"), &value_u64));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("   123"), &value_d));

  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(AZ_SPAN_FROM_STR("\n123"), &value_i32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou32(AZ_SPAN_FROM_STR("\n123"), &value_u32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi64(AZ_SPAN_FROM_STR("\n123"), &value_i64));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou64(AZ_SPAN_FROM_STR("\n123"), &value_u64));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("\n123"), &value_d));

  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(AZ_SPAN_FROM_STR("a123"), &value_i32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou32(AZ_SPAN_FROM_STR("a123"), &value_u32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi64(AZ_SPAN_FROM_STR("a123"), &value_i64));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou64(AZ_SPAN_FROM_STR("a123"), &value_u64));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("a123"), &value_d));

  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(AZ_SPAN_FROM_STR("- 123"), &value_i32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou32(AZ_SPAN_FROM_STR("- 123"), &value_u32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi64(AZ_SPAN_FROM_STR("- 123"), &value_i64));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou64(AZ_SPAN_FROM_STR("- 123"), &value_u64));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("- 123"), &value_d));

  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(AZ_SPAN_FROM_STR("-\n123"), &value_i32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou32(AZ_SPAN_FROM_STR("-\n123"), &value_u32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi64(AZ_SPAN_FROM_STR("-\n123"), &value_i64));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou64(AZ_SPAN_FROM_STR("-\n123"), &value_u64));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(AZ_SPAN_FROM_STR("-\n123"), &value_d));
  PASS();
}

TEST az_span_ato_number_no_out_of_bounds_reads(void) {
  int32_t value_i32 = 0;
  double value_d = 0;

  az_span source = AZ_SPAN_FROM_STR("   123456");

  /* Makes sure we only read and parse up to the character '3', since that is
   * the last character */
  /* within the span slice */
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(az_span_slice(source, 0, 6), &value_i32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(az_span_slice(source, 0, 6), &value_d));

  ASSERT_EQ(AZ_OK, az_span_atoi32(az_span_slice(source, 3, 6), &value_i32));
  ASSERT_EQ(123, value_i32);
  ASSERT_EQ(AZ_OK, az_span_atod(az_span_slice(source, 3, 6), &value_d));
  ASSERT_EQ(123, value_d);

  source = AZ_SPAN_FROM_STR("   123A");
  /* Makes sure we only read and parse up to the character '3', since that is
   * the last character */
  /* within the span slice */
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(az_span_slice(source, 0, 6), &value_i32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(az_span_slice(source, 0, 6), &value_d));

  ASSERT_EQ(AZ_OK, az_span_atoi32(az_span_slice(source, 3, 6), &value_i32));
  ASSERT_EQ(123, value_i32);
  ASSERT_EQ(AZ_OK, az_span_atod(az_span_slice(source, 3, 6), &value_d));
  ASSERT_EQ(123, value_d);

  source = AZ_SPAN_FROM_STR("   123.");
  /* Makes sure we only read and parse up to the character '3', since that is
   * the last character */
  /* within the span slice */
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(az_span_slice(source, 0, 6), &value_i32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(az_span_slice(source, 0, 6), &value_d));

  ASSERT_EQ(AZ_OK, az_span_atoi32(az_span_slice(source, 3, 6), &value_i32));
  ASSERT_EQ(123, value_i32);
  ASSERT_EQ(AZ_OK, az_span_atod(az_span_slice(source, 3, 6), &value_d));
  ASSERT_EQ(123, value_d);

  source = AZ_SPAN_FROM_STR("   123-");
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(az_span_slice(source, 0, 6), &value_i32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(az_span_slice(source, 0, 6), &value_d));

  ASSERT_EQ(AZ_OK, az_span_atoi32(az_span_slice(source, 3, 6), &value_i32));
  ASSERT_EQ(123, value_i32);
  ASSERT_EQ(AZ_OK, az_span_atod(az_span_slice(source, 3, 6), &value_d));
  ASSERT_EQ(123, value_d);

  source = AZ_SPAN_FROM_STR("   12-4");
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(az_span_slice(source, 0, 6), &value_i32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(az_span_slice(source, 0, 6), &value_d));

  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atoi32(az_span_slice(source, 3, 6), &value_i32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atod(az_span_slice(source, 3, 6), &value_d));

  source = AZ_SPAN_FROM_STR("n1");
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR, az_span_atoi32(source, &value_i32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR, az_span_atod(source, &value_d));
  PASS();
}

TEST az_span_to_str_test(void) {
  az_span sample = AZ_SPAN_FROM_STR("hello World!");
  char str[20];

  enum az_result_core rc = az_span_to_str(str, 20, sample);
  ASSERT_EQ(AZ_OK, rc);
  ASSERT_STR_EQ("hello World!", str);
  PASS();
}

TEST az_span_find_beginning_success(void) {
  az_span span = AZ_SPAN_FROM_STR("abcdefgabcdefg");
  az_span target = AZ_SPAN_FROM_STR("abc");

  {
    size_t out_index;
    ASSERT_EQ(AZ_OK, az_span_find(span, target, &out_index));
    ASSERT_EQ(0, out_index);
  }
  PASS();
}

TEST az_span_find_middle_success(void) {
  az_span span = AZ_SPAN_FROM_STR("abcdefgabcdefg");
  az_span target = AZ_SPAN_FROM_STR("gab");

  {
    size_t out_index;
    ASSERT_EQ(AZ_OK, az_span_find(span, target, &out_index));
    ASSERT_EQ(6, out_index);
  }
  PASS();
}

TEST az_span_find_end_success(void) {
  az_span span = AZ_SPAN_FROM_STR("abcdefgabcdefgh");
  az_span target = AZ_SPAN_FROM_STR("efgh");

  {
    size_t out_index;
    ASSERT_EQ(AZ_OK, az_span_find(span, target, &out_index));
    ASSERT_EQ(11, out_index);
  }
  PASS();
}

TEST az_span_find_source_target_identical_success(void) {
  az_span span = AZ_SPAN_FROM_STR("abcdefgabcdefg");
  az_span target = AZ_SPAN_FROM_STR("abcdefgabcdefg");

  {
    size_t out_index;
    ASSERT_EQ(AZ_OK, az_span_find(span, target, &out_index));
    ASSERT_EQ(0, out_index);
  }
  PASS();
}

TEST az_span_find_not_found_fail(void) {
  az_span span = AZ_SPAN_FROM_STR("abcdefgabcdefg");
  az_span target = AZ_SPAN_FROM_STR("abd");

  {
    size_t out_index;
    ASSERT_EQ(AZ_ERROR_ITEM_NOT_FOUND, az_span_find(span, target, &out_index));
  }
  PASS();
}

TEST az_span_find_error_cases_fail(void) {
  az_span span = AZ_SPAN_FROM_STR("abcdefgabcdefg");
  az_span target = AZ_SPAN_FROM_STR("abd");

  {
    size_t out_index;
    ASSERT_EQ(AZ_OK,
              az_span_find(az_span_empty(), az_span_empty(), &out_index));
    ASSERT_EQ(0, out_index);
  }
  {
    size_t out_index;
    ASSERT_EQ(AZ_OK, az_span_find(span, az_span_empty(), &out_index));
    ASSERT_EQ(0, out_index);
  }
  {
    size_t out_index;
    ASSERT_EQ(AZ_ERROR_ITEM_NOT_FOUND,
              az_span_find(az_span_empty(), target, &out_index));
  }
  PASS();
}

TEST az_span_find_target_longer_than_source_fails(void) {
  az_span span = AZ_SPAN_FROM_STR("aa");
  az_span target = AZ_SPAN_FROM_STR("aaa");

  {
    size_t out_index;
    ASSERT_EQ(AZ_ERROR_ITEM_NOT_FOUND, az_span_find(span, target, &out_index));
  }
  PASS();
}

TEST az_span_find_target_overlap_continuation_of_source_fails(void) {
  az_span span = AZ_SPAN_FROM_STR("abcd");
  az_span target = AZ_SPAN_FROM_STR("cde");

  {
    size_t out_index;
    ASSERT_EQ(AZ_ERROR_ITEM_NOT_FOUND, az_span_find(span, target, &out_index));
  }
  PASS();
}

TEST az_span_find_target_more_chars_than_prefix_of_source_fails(void) {
  az_span span = AZ_SPAN_FROM_STR("abcd");
  az_span target = AZ_SPAN_FROM_STR("zab");

  {
    size_t out_index;
    ASSERT_EQ(AZ_ERROR_ITEM_NOT_FOUND, az_span_find(span, target, &out_index));
  }
  PASS();
}

TEST az_span_find_overlapping_target_success(void) {
  az_span span = AZ_SPAN_FROM_STR("abcdefghij");
  az_span target = az_span_slice(span, 6, 9);

  {
    size_t out_index;
    ASSERT_EQ(AZ_OK, az_span_find(span, target, &out_index));
    ASSERT_EQ(6, out_index);
  }
  PASS();
}

TEST az_span_find_embedded_NULLs_success(void) {
  az_span span = AZ_SPAN_FROM_STR("abcd\0\0fghij");
  az_span target = AZ_SPAN_FROM_STR("\0\0");

  {
    size_t out_index;
    ASSERT_EQ(AZ_OK, az_span_find(span, target, &out_index));
    ASSERT_EQ(4, out_index);
  }
  PASS();
}

TEST az_span_find_capacity_checks_success(void) {
  uint8_t buffer[] = "aaaa";

  {
    size_t out_index;
    ASSERT_EQ(AZ_OK, az_span_find(az_span_create(buffer, 2),
                                  az_span_create(buffer, 2), &out_index));
    ASSERT_EQ(0, out_index);
  }
  {
    size_t out_index;
    ASSERT_EQ(AZ_OK, az_span_find(az_span_create(buffer, 2),
                                  az_span_create(buffer, 0), &out_index));
    ASSERT_EQ(0, out_index);
  }
  {
    size_t out_index;
    ASSERT_EQ(AZ_OK, az_span_find(az_span_create(buffer, 0),
                                  az_span_create(buffer, 0), &out_index));
    ASSERT_EQ(0, out_index);
  }

  {
    size_t out_index;
    ASSERT_EQ(AZ_OK, az_span_find(az_span_create(buffer, 2),
                                  az_span_create(buffer + 1, 2), &out_index));
    ASSERT_EQ(0, out_index);
  }
  {
    size_t out_index;
    ASSERT_EQ(AZ_OK, az_span_find(az_span_create(buffer + 1, 2),
                                  az_span_create(buffer, 2), &out_index));
    ASSERT_EQ(0, out_index);
  }
  {
    size_t out_index;
    ASSERT_EQ(AZ_OK, az_span_find(az_span_create(buffer + 1, 2),
                                  az_span_create(buffer + 1, 2), &out_index));
    ASSERT_EQ(0, out_index);
  }
  {
    size_t out_index;
    ASSERT_EQ(AZ_OK, az_span_find(az_span_create(buffer, 2),
                                  az_span_create(buffer + 2, 2), &out_index));
    ASSERT_EQ(0, out_index);
  }
  {
    size_t out_index;
    ASSERT_EQ(AZ_OK, az_span_find(az_span_create(buffer + 2, 2),
                                  az_span_create(buffer, 2), &out_index));
    ASSERT_EQ(0, out_index);
  }
  PASS();
}

TEST az_span_find_overlapping_checks_success(void) {
  az_span span = AZ_SPAN_FROM_STR("abcdefghij");
  az_span source = az_span_slice(span, 1, 4);
  az_span target = az_span_slice(span, 6, 9);
  {
    size_t out_index;
    ASSERT_EQ(AZ_ERROR_ITEM_NOT_FOUND,
              az_span_find(source, target, &out_index));
  }
  {
    size_t out_index;
    ASSERT_EQ(AZ_ERROR_ITEM_NOT_FOUND,
              az_span_find(source, az_span_slice(span, 1, 5), &out_index));
  }
  {
    size_t out_index;
    ASSERT_EQ(AZ_OK,
              az_span_find(source, az_span_slice(span, 2, 4), &out_index));
    ASSERT_EQ(1, out_index);
  }

  PASS();
}

TEST az_span_i64toa_test(void) {
  uint8_t buffer[100];
  az_span b_span = AZ_SPAN_FROM_BUFFER(buffer);
  az_span remainder;
  size_t size_before_write = az_span_size(b_span);
  int64_t number = 123;
  az_span number_str = AZ_SPAN_FROM_STR("123");
  uint64_t reverse;

  ASSERT_EQ(AZ_OK, az_span_i64toa(b_span, number, &remainder));
  ASSERT_EQ(az_span_size(b_span), size_before_write);
  /* remainder should be size minus number of digits (3) */
  ASSERT_EQ(size_before_write - 3, az_span_size(remainder));

  /* create az_span for written data */
  b_span = az_span_create(az_span_ptr(b_span),
                          az_span_size(b_span) - az_span_size(remainder));

  ASSERT(az_span_is_content_equal(b_span, number_str));

  /* convert back */
  reverse = 0;
  ASSERT_EQ(AZ_OK, az_span_atou64(b_span, &reverse));
  ASSERT_EQ((uint64_t)number, reverse);

  PASS();
}

TEST az_span_i64toa_negative_number_test(void) {
  uint8_t buffer[100];
  az_span b_span = AZ_SPAN_FROM_BUFFER(buffer);
  az_span remainder;
  size_t size_before_write = az_span_size(b_span);
  int64_t number = -123;
  az_span number_str = AZ_SPAN_FROM_STR("-123");
  int64_t reverse;

  ASSERT_EQ(AZ_OK, az_span_i64toa(b_span, number, &remainder));
  ASSERT_EQ(az_span_size(b_span), size_before_write);
  /* remainder should be size minus number of digits (4) */
  ASSERT_EQ(size_before_write - 4, az_span_size(remainder));

  /* create az_span for written data */
  b_span = az_span_create(az_span_ptr(b_span),
                          az_span_size(b_span) - az_span_size(remainder));

  ASSERT(az_span_is_content_equal(b_span, number_str));

  reverse = 0;
  ASSERT_EQ(AZ_OK, az_span_atoi64(b_span, &reverse));
  ASSERT_EQ(number, reverse);
  PASS();
}

TEST az_span_slice_to_end_test(void) {
  uint8_t raw_buffer[20];
  az_span buffer = AZ_SPAN_FROM_BUFFER(raw_buffer);

  ASSERT_EQ(20, az_span_size(buffer));

  {
    az_span result = az_span_slice_to_end(buffer, 1);
    ASSERT_EQ(19, az_span_size(result));

    result = az_span_slice_to_end(buffer, 5);
    ASSERT_EQ(15, az_span_size(result));
    PASS();
  }
}

TEST az_span_test_macro_only_allows_byte_buffers(void) {

  {
    uint8_t uint8_buffer[2];
    ASSERT_EQ(1, _az_IS_ARRAY(uint8_buffer));
    ASSERT_EQ(1, _az_IS_BYTE_ARRAY(uint8_buffer));
    {
      az_span valid = AZ_SPAN_FROM_BUFFER(uint8_buffer);
      ASSERT_EQ(2, az_span_size(valid));
    }
  }

  {
    char char_buffer[2];
    ASSERT_EQ(1, _az_IS_ARRAY(char_buffer));
    ASSERT_EQ(1, _az_IS_BYTE_ARRAY(char_buffer));
    {
      az_span valid = AZ_SPAN_FROM_BUFFER(char_buffer);
      ASSERT_EQ(2, az_span_size(valid));
    }
  }

  {
    uint32_t uint32_buffer[2];
    volatile int is_arr = _az_IS_ARRAY(uint32_buffer);
    volatile int is_byte_arr = _az_IS_BYTE_ARRAY(uint32_buffer);
    ASSERT_EQ(1, is_arr);
    ASSERT_EQ(0, is_byte_arr);
  }

  {
    uint8_t x = 1;
    uint8_t *p1 = &x;
    ASSERT_EQ(0, _az_IS_ARRAY(p1));
    ASSERT_EQ(0, _az_IS_BYTE_ARRAY(p1));
  }

  {
    const char *p1 = "HELLO";
    ASSERT_EQ(0, _az_IS_ARRAY(p1));
    ASSERT_EQ(0, _az_IS_BYTE_ARRAY(p1));
  }
  PASS();
}

TEST az_span_create_from_str_succeeds(void) {
  const char *str = "HelloWorld";
  az_span buffer = az_span_create_from_str(str);

  ASSERT_EQ(10, az_span_size(buffer));
  ASSERT(az_span_ptr(buffer) != NULL);
  ASSERT((const char *)az_span_ptr(buffer) == str);
  PASS();
}

TEST az_span_create_from_literal_and_const_succeeds(void) {
  az_span s1 = az_span_create_from_str("void foo()");
  az_span s2 = az_span_create_from_str_of_size("void foo()", 10);
  az_span s3 = AZ_SPAN_FROM_STR("void foo()");
  const uint8_t raw[] = {1, 2, 3, 4};
  az_span s4 = az_span_create_from_const_u8(raw, 4);

  ASSERT_EQ(10, az_span_size(s1));
  ASSERT_EQ(10, az_span_size(s2));
  ASSERT_EQ(10, az_span_size(s3));
  ASSERT(az_span_is_content_equal(s1, s2));
  ASSERT(az_span_is_content_equal(s1, s3));
  ASSERT_EQ(4, az_span_size(s4));
  ASSERT(az_span_ptr(s4) == raw);
  PASS();
}

TEST az_span_copy_uint8_succeeds(void) {
  uint8_t raw_buffer[15];
  az_span buffer = AZ_SPAN_FROM_BUFFER(raw_buffer);

  enum az_result_core rc = az_span_copy_u8(buffer, 'a', &buffer);
  ASSERT_EQ(AZ_OK, rc);
  ASSERT_EQ(14, az_span_size(buffer));
  rc = az_span_copy_u8(buffer, 'b', &buffer);
  ASSERT_EQ(AZ_OK, rc);
  ASSERT_EQ(13, az_span_size(buffer));
  rc = az_span_copy_u8(buffer, 'c', &buffer);
  ASSERT_EQ(AZ_OK, rc);
  ASSERT_EQ(12, az_span_size(buffer));

  ASSERT(az_span_is_content_equal(
      az_span_slice(AZ_SPAN_FROM_BUFFER(raw_buffer), 0, 3),
      AZ_SPAN_FROM_STR("abc")));
  PASS();
}

TEST az_span_i32toa_succeeds(void) {
  int32_t v = 12345;
  uint8_t raw_buffer[15];
  az_span buffer = AZ_SPAN_FROM_BUFFER(raw_buffer);
  az_span out_span;

  ASSERT(az_result_succeeded(az_span_i32toa(buffer, v, &out_span)));
  ASSERT_EQ(10, az_span_size(out_span));
  ASSERT(az_span_is_content_equal(
      az_span_slice(AZ_SPAN_FROM_BUFFER(raw_buffer), 0, 5),
      AZ_SPAN_FROM_STR("12345")));
  PASS();
}

TEST az_span_i32toa_negative_succeeds(void) {
  int32_t v = -12345;
  uint8_t raw_buffer[15];
  az_span buffer = AZ_SPAN_FROM_BUFFER(raw_buffer);
  az_span out_span;

  ASSERT(az_result_succeeded(az_span_i32toa(buffer, v, &out_span)));
  ASSERT_EQ(9, az_span_size(out_span));
  ASSERT(az_span_is_content_equal(
      az_span_slice(AZ_SPAN_FROM_BUFFER(raw_buffer), 0, 6),
      AZ_SPAN_FROM_STR("-12345")));
  PASS();
}

TEST az_span_i32toa_zero_succeeds(void) {
  int32_t v = 0;
  uint8_t raw_buffer[15];
  az_span buffer = AZ_SPAN_FROM_BUFFER(raw_buffer);
  az_span out_span;

  ASSERT(az_result_succeeded(az_span_i32toa(buffer, v, &out_span)));
  ASSERT_EQ(14, az_span_size(out_span));
  ASSERT(az_span_is_content_equal(
      az_span_slice(AZ_SPAN_FROM_BUFFER(raw_buffer), 0, 1),
      AZ_SPAN_FROM_STR("0")));
  PASS();
}

TEST az_span_i32toa_max_int_succeeds(void) {
  int32_t v = 2147483647;
  uint8_t raw_buffer[15];
  az_span buffer = AZ_SPAN_FROM_BUFFER(raw_buffer);
  az_span out_span;

  ASSERT(az_result_succeeded(az_span_i32toa(buffer, v, &out_span)));
  ASSERT_EQ(5, az_span_size(out_span));
  ASSERT(az_span_is_content_equal(
      az_span_slice(AZ_SPAN_FROM_BUFFER(raw_buffer), 0, 10),
      AZ_SPAN_FROM_STR("2147483647")));
  PASS();
}

TEST az_span_i32toa_overflow_fails(void) {
  int32_t v = 2147483647;
  uint8_t raw_buffer[4];
  az_span buffer = AZ_SPAN_FROM_BUFFER(raw_buffer);
  az_span out_span = az_span_empty();

  memset(raw_buffer, 'X', sizeof(raw_buffer));
  ASSERT(az_span_i32toa(buffer, v, &out_span) == AZ_ERROR_NOT_ENOUGH_SPACE);
  ASSERT_EQ(sizeof(raw_buffer), az_span_size(out_span));
  ASSERT_EQ(az_span_ptr(buffer), az_span_ptr(out_span));
  ASSERT_MEM_EQ("XXXX", raw_buffer, sizeof(raw_buffer));
  PASS();
}

TEST az_span_u32toa_succeeds(void) {
  uint32_t v = 12345;
  uint8_t raw_buffer[15];
  az_span buffer = AZ_SPAN_FROM_BUFFER(raw_buffer);
  az_span out_span;

  ASSERT(az_result_succeeded(az_span_u32toa(buffer, v, &out_span)));
  ASSERT_EQ(10, az_span_size(out_span));
  ASSERT(az_span_is_content_equal(
      az_span_slice(AZ_SPAN_FROM_BUFFER(raw_buffer), 0, 5),
      AZ_SPAN_FROM_STR("12345")));
  PASS();
}

TEST az_span_u32toa_zero_succeeds(void) {
  uint32_t v = 0;
  uint8_t raw_buffer[15];
  az_span buffer = AZ_SPAN_FROM_BUFFER(raw_buffer);
  az_span out_span;

  ASSERT(az_result_succeeded(az_span_u32toa(buffer, v, &out_span)));
  ASSERT_EQ(14, az_span_size(out_span));
  ASSERT(az_span_is_content_equal(
      az_span_slice(AZ_SPAN_FROM_BUFFER(raw_buffer), 0, 1),
      AZ_SPAN_FROM_STR("0")));
  PASS();
}

TEST az_span_u32toa_max_uint_succeeds(void) {
  uint32_t v = 4294967295U;
  uint8_t raw_buffer[15];
  az_span buffer = AZ_SPAN_FROM_BUFFER(raw_buffer);
  az_span out_span;

  ASSERT(az_result_succeeded(az_span_u32toa(buffer, v, &out_span)));
  ASSERT_EQ(5, az_span_size(out_span));
  ASSERT(az_span_is_content_equal(
      az_span_slice(AZ_SPAN_FROM_BUFFER(raw_buffer), 0, 10),
      AZ_SPAN_FROM_STR("4294967295")));
  PASS();
}

TEST az_span_u32toa_overflow_fails(void) {
  uint32_t v = 2147483647;
  uint8_t raw_buffer[4];
  az_span buffer = AZ_SPAN_FROM_BUFFER(raw_buffer);
  az_span out_span = az_span_empty();

  memset(raw_buffer, 'X', sizeof(raw_buffer));
  ASSERT(az_span_u32toa(buffer, v, &out_span) == AZ_ERROR_NOT_ENOUGH_SPACE);
  ASSERT_EQ(sizeof(raw_buffer), az_span_size(out_span));
  ASSERT_EQ(az_span_ptr(buffer), az_span_ptr(out_span));
  ASSERT_MEM_EQ("XXXX", raw_buffer, sizeof(raw_buffer));
  PASS();
}

#define AZ_SPAN_DTOA_SUCCEEDS_HELPER(v, fractional_digits, expected)           \
  do {                                                                         \
    double round_trip;                                                         \
    az_span buffer = AZ_SPAN_FROM_BUFFER(raw_buffer),                          \
            out_span = az_span_empty(), output;                                \
    ASSERT(az_result_succeeded(                                                \
        az_span_dtoa(buffer, v, fractional_digits, &out_span)));               \
    output = az_span_slice(buffer, 0, _az_span_diff(out_span, buffer));        \
    ASSERT_MEM_EQ(az_span_ptr(expected), az_span_ptr(output),                  \
                  az_span_size(expected));                                     \
    ASSERT(az_result_succeeded(                                                \
        az_span_dtoa(buffer, v, fractional_digits, &out_span)));               \
    round_trip = 0;                                                            \
    ASSERT(az_result_succeeded(az_span_atod(output, &round_trip)));            \
    ASSERT(fabs((v) - round_trip) < 0.01);                                     \
  } while ((void)0, 0)

TEST az_span_dtoa_succeeds(void) {
  /* We don't need more than 33 bytes to hold the supported doubles: */
  /* [-][0-9]{16}.[0-9]{15}, i.e. 1+16+1+15 */
  uint8_t raw_buffer[33] = {0};

  AZ_SPAN_DTOA_SUCCEEDS_HELPER(0, 15, AZ_SPAN_FROM_STR("0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1., 15, AZ_SPAN_FROM_STR("1"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1.e3, 15, AZ_SPAN_FROM_STR("1000"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-0, 15, AZ_SPAN_FROM_STR("0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(0.0, 15, AZ_SPAN_FROM_STR("0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1, 15, AZ_SPAN_FROM_STR("1"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-1, 15, AZ_SPAN_FROM_STR("-1"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1.0, 15, AZ_SPAN_FROM_STR("1"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-1.0, 15, AZ_SPAN_FROM_STR("-1"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(12345, 15, AZ_SPAN_FROM_STR("12345"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-12345, 15, AZ_SPAN_FROM_STR("-12345"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(123.123, 15,
                               AZ_SPAN_FROM_STR("123.123000000000004"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(123.1230, 15,
                               AZ_SPAN_FROM_STR("123.123000000000004"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(123.0100, 15,
                               AZ_SPAN_FROM_STR("123.010000000000005"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(123.001, 15,
                               AZ_SPAN_FROM_STR("123.001000000000004"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(0.000000000000001, 15,
                               AZ_SPAN_FROM_STR("0.000000000000001"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1.0000000001, 15,
                               AZ_SPAN_FROM_STR("1.0000000001"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-1.0000000001, 15,
                               AZ_SPAN_FROM_STR("-1.0000000001"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(100.001, 15,
                               AZ_SPAN_FROM_STR("100.001000000000004"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(100.00100, 15,
                               AZ_SPAN_FROM_STR("100.001000000000004"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(00100.001, 15,
                               AZ_SPAN_FROM_STR("100.001000000000004"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(00100.00100, 15,
                               AZ_SPAN_FROM_STR("100.001000000000004"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(0.001, 15, AZ_SPAN_FROM_STR("0.001"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(0.0012, 15,
                               AZ_SPAN_FROM_STR("0.001199999999999"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1.2e4, 15, AZ_SPAN_FROM_STR("12000"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1.2e-4, 15, AZ_SPAN_FROM_STR("0.00012"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1.2e+4, 15, AZ_SPAN_FROM_STR("12000"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-1.2e4, 15, AZ_SPAN_FROM_STR("-12000"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-1.2e-4, 15, AZ_SPAN_FROM_STR("-0.00012"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(0.0001, 15, AZ_SPAN_FROM_STR("0.0001"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(0.00102, 15, AZ_SPAN_FROM_STR("0.00102"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(.34567, 15, AZ_SPAN_FROM_STR("0.34567"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(+.34567, 15, AZ_SPAN_FROM_STR("0.34567"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-.34567, 15, AZ_SPAN_FROM_STR("-0.34567"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(9876.54321, 15,
                               AZ_SPAN_FROM_STR("9876.543209999999817"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-9876.54321, 15,
                               AZ_SPAN_FROM_STR("-9876.543209999999817"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(987654.321, 15,
                               AZ_SPAN_FROM_STR("987654.320999999996274"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-987654.321, 15,
                               AZ_SPAN_FROM_STR("-987654.320999999996274"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(987654.0000321, 15,
                               AZ_SPAN_FROM_STR("987654.000032100011594"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(2147483647, 15, AZ_SPAN_FROM_STR("2147483647"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(2 * (double)1073741824, 15,
                               AZ_SPAN_FROM_STR("2147483648"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-2147483647 - 1, 15,
                               AZ_SPAN_FROM_STR("-2147483648"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(4503599627370496.0, 15,
                               AZ_SPAN_FROM_STR("4503599627370496"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(9007199254740991.0, 15,
                               AZ_SPAN_FROM_STR("9007199254740991"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER((double)4503599627370496.2, 15,
                               AZ_SPAN_FROM_STR("4503599627370496"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1e15, 15, AZ_SPAN_FROM_STR("1000000000000000"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-1e15, 15,
                               AZ_SPAN_FROM_STR("-1000000000000000"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1.8e10, 15, AZ_SPAN_FROM_STR("18000000000"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-1.8e10, 15, AZ_SPAN_FROM_STR("-18000000000"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1e-15, 15,
                               AZ_SPAN_FROM_STR("0.000000000000001"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1e-10, 15, AZ_SPAN_FROM_STR("0.0000000001"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1e-5, 15, AZ_SPAN_FROM_STR("0.00001"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(0.1234567890123456, 15,
                               AZ_SPAN_FROM_STR("0.123456789012345"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(123456789012345.123456789012340000, 15,
                               AZ_SPAN_FROM_STR("123456789012345.125"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1000000000000.123456789012340000, 15,
                               AZ_SPAN_FROM_STR("1000000000000.1234130859375"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(123456789012345.1234567890123400001, 15,
                               AZ_SPAN_FROM_STR("123456789012345.125"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1000000000000.1234567890123400001, 15,
                               AZ_SPAN_FROM_STR("1000000000000.1234130859375"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(12345.123e-15, 15,
                               AZ_SPAN_FROM_STR("0.000000000012345"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(12345.12300000010e5, 15,
                               AZ_SPAN_FROM_STR("1234512300.000010013580322"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1e-300, 15, AZ_SPAN_FROM_STR("0"));

  AZ_SPAN_DTOA_SUCCEEDS_HELPER(0, 2, AZ_SPAN_FROM_STR("0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1., 2, AZ_SPAN_FROM_STR("1"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1.e3, 2, AZ_SPAN_FROM_STR("1000"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-0, 2, AZ_SPAN_FROM_STR("0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(0.0, 2, AZ_SPAN_FROM_STR("0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1, 2, AZ_SPAN_FROM_STR("1"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-1, 2, AZ_SPAN_FROM_STR("-1"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1.0, 2, AZ_SPAN_FROM_STR("1"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-1.0, 2, AZ_SPAN_FROM_STR("-1"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(12345, 2, AZ_SPAN_FROM_STR("12345"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-12345, 2, AZ_SPAN_FROM_STR("-12345"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(123.123, 2, AZ_SPAN_FROM_STR("123.12"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(123.1230, 2, AZ_SPAN_FROM_STR("123.12"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(123.0100, 2, AZ_SPAN_FROM_STR("123.01"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(123.001, 2, AZ_SPAN_FROM_STR("123"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(0.000000000000001, 2, AZ_SPAN_FROM_STR("0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1.0000000001, 2, AZ_SPAN_FROM_STR("1"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-1.0000000001, 2, AZ_SPAN_FROM_STR("-1"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(100.001, 2, AZ_SPAN_FROM_STR("100"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(100.00100, 2, AZ_SPAN_FROM_STR("100"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(00100.001, 2, AZ_SPAN_FROM_STR("100"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(00100.00100, 2, AZ_SPAN_FROM_STR("100"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(0.001, 2, AZ_SPAN_FROM_STR("0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(0.0012, 2, AZ_SPAN_FROM_STR("0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1.2e4, 2, AZ_SPAN_FROM_STR("12000"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1.2e-4, 2, AZ_SPAN_FROM_STR("0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1.2e+4, 2, AZ_SPAN_FROM_STR("12000"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-1.2e4, 2, AZ_SPAN_FROM_STR("-12000"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-1.2e-4, 2, AZ_SPAN_FROM_STR("-0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(0.0001, 2, AZ_SPAN_FROM_STR("0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(0.00102, 2, AZ_SPAN_FROM_STR("0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(.34567, 2, AZ_SPAN_FROM_STR("0.34"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(+.34567, 2, AZ_SPAN_FROM_STR("0.34"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-.34567, 2, AZ_SPAN_FROM_STR("-0.34"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(9876.54321, 2, AZ_SPAN_FROM_STR("9876.54"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-9876.54321, 2, AZ_SPAN_FROM_STR("-9876.54"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(987654.321, 2, AZ_SPAN_FROM_STR("987654.32"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-987654.321, 2, AZ_SPAN_FROM_STR("-987654.32"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(987654.0000321, 2, AZ_SPAN_FROM_STR("987654"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(2147483647, 2, AZ_SPAN_FROM_STR("2147483647"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(2 * (double)1073741824, 2,
                               AZ_SPAN_FROM_STR("2147483648"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-2147483647 - 1, 2,
                               AZ_SPAN_FROM_STR("-2147483648"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(4503599627370496.0, 2,
                               AZ_SPAN_FROM_STR("4503599627370496"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(9007199254740991.0, 2,
                               AZ_SPAN_FROM_STR("9007199254740991"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER((double)4503599627370496.2, 2,
                               AZ_SPAN_FROM_STR("4503599627370496"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1e15, 2, AZ_SPAN_FROM_STR("1000000000000000"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-1e15, 2, AZ_SPAN_FROM_STR("-1000000000000000"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1.8e10, 2, AZ_SPAN_FROM_STR("18000000000"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(-1.8e10, 2, AZ_SPAN_FROM_STR("-18000000000"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1e-15, 2, AZ_SPAN_FROM_STR("0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1e-10, 2, AZ_SPAN_FROM_STR("0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1e-5, 2, AZ_SPAN_FROM_STR("0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(0.1234567890123456, 2, AZ_SPAN_FROM_STR("0.12"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(123456789012345.123456789012340000, 2,
                               AZ_SPAN_FROM_STR("123456789012345.12"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1000000000000.123456789012340000, 2,
                               AZ_SPAN_FROM_STR("1000000000000.12"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(123456789012345.1234567890123400001, 2,
                               AZ_SPAN_FROM_STR("123456789012345.12"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1000000000000.1234567890123400001, 2,
                               AZ_SPAN_FROM_STR("1000000000000.12"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(12345.123e-15, 2, AZ_SPAN_FROM_STR("0"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(12345.12300000010e5, 2,
                               AZ_SPAN_FROM_STR("1234512300"));
  AZ_SPAN_DTOA_SUCCEEDS_HELPER(1e-300, 2, AZ_SPAN_FROM_STR("0"));

  PASS();
}

TEST az_span_dtoa_overflow_fails(void) {
  /* We don't need more than 33 bytes to hold the supported doubles: */
  /* [-][0-9]{16}.[0-9]{15}, i.e. 1+16+1+15 */
  uint8_t raw_buffer[33];
  az_span buff = AZ_SPAN_FROM_BUFFER(raw_buffer);
  az_span o;

  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 0), 0, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 0), 1., 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 3), 1.e3, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 0), 1, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 1), -1, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 4), 12345, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 5), -12345, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 10), 123.123, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 5), 123.0100, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_dtoa(az_span_slice(buff, 0, 16),
                                                    0.000000000000001, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 11), 1.0000000001, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 12), -1.0000000001, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 7), 100.001, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 4), 0.001, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 10), 0.0012, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 4), 1.2e4, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 6), 1.2e-4, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 4), 1.2e+4, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 5), -1.2e4, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 7), -1.2e-4, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 4), 0.0001, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 5), 0.00102, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 5), .34567, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 6), -.34567, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 10), 9876.54321, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 11), -9876.54321, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 10), 987654.321, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 11), -987654.321, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 10), 987654.0000321, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 9), 2147483647, 15, &o));
  ASSERT_EQ(
      AZ_ERROR_NOT_ENOUGH_SPACE,
      az_span_dtoa(az_span_slice(buff, 0, 9), 2 * (double)1073741824, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 10), -2147483647 - 1, 15, &o));
  ASSERT_EQ(
      AZ_ERROR_NOT_ENOUGH_SPACE,
      az_span_dtoa(az_span_slice(buff, 0, 15), 4503599627370496.0, 15, &o));
  ASSERT_EQ(
      AZ_ERROR_NOT_ENOUGH_SPACE,
      az_span_dtoa(az_span_slice(buff, 0, 15), 9007199254740991.0, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 15), (double)4503599627370496.2,
                         15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 14), 1e15, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 15), -1e15, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 10), 1.8e10, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 11), -1.8e10, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 15), 1e-15, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 10), 1e-10, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 5), 1e-5, 15, &o));
  ASSERT_EQ(
      AZ_ERROR_NOT_ENOUGH_SPACE,
      az_span_dtoa(az_span_slice(buff, 0, 16), 0.1234567890123456, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 18),
                         123456789012345.123456789012340000, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 26),
                         1000000000000.1234567890123400001, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 16), 12345.123e-15, 15, &o));
  ASSERT_EQ(
      AZ_ERROR_NOT_ENOUGH_SPACE,
      az_span_dtoa(az_span_slice(buff, 0, 25), 12345.12300000010e5, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 0), 1e-300, 15, &o));

  /* Verify partial writes are scrubbed and out_span is restored on failure */
  memset(raw_buffer, 'X', sizeof(raw_buffer));
  o = az_span_empty();
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            az_span_dtoa(az_span_slice(buff, 0, 2), -1.23, 2, &o));
  ASSERT_EQ(2, az_span_size(o));
  ASSERT_EQ(az_span_ptr(buff), az_span_ptr(o));
  ASSERT_EQ(0, raw_buffer[0]);
  ASSERT_EQ(0, raw_buffer[1]);
  ASSERT_EQ('X', raw_buffer[2]);

  PASS();
}

TEST az_span_dtoa_too_large(void) {
  /* We don't need more than 33 bytes to hold the supported doubles: */
  /* [-][0-9]{16}.[0-9]{15}, i.e. 1+16+1+15 */
  uint8_t raw_buffer[33] = {0};
  az_span buff = AZ_SPAN_FROM_BUFFER(raw_buffer);
  az_span o = az_span_empty();

  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED,
            az_span_dtoa(buff, 9007199254740992.0, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED,
            az_span_dtoa(buff, (double)9007199254740993.0, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED,
            az_span_dtoa(buff, (double)45035996273704961.0, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED,
            az_span_dtoa(buff, 2147483647 * (double)4294967298.0, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED,
            az_span_dtoa(buff, -2147483647 * (double)4294967298.0, 15, &o));
  ASSERT_EQ(0, raw_buffer[0]);
  ASSERT_EQ(sizeof(raw_buffer), az_span_size(o));
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED,
            az_span_dtoa(buff, (double)1844674407370955100.0, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED,
            az_span_dtoa(buff, (double)1.844674407370955e+19, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED,
            az_span_dtoa(buff, (double)1.8446744073709551e+19, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED,
            az_span_dtoa(buff, (double)1.8446744073709552e+19, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED,
            az_span_dtoa(buff,
                         (double)(((uint64_t)0xFFFFFFFF << 32) | 0xFFFFFFFF),
                         15, &o));
  ASSERT_EQ(
      AZ_ERROR_NOT_SUPPORTED,
      az_span_dtoa(buff, 18446744073709551615.18446744073709551615, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED, az_span_dtoa(buff, 1e16, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED, az_span_dtoa(buff, 12345.123e15, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED, az_span_dtoa(buff, -12345.123e15, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED, az_span_dtoa(buff, 1e300, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED, az_span_dtoa(buff, -1e300, 15, &o));
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED, az_span_dtoa(buff, 1.7e308, 15, &o));

  PASS();
}

TEST az_span_copy_empty(void) {
  uint8_t buff[10] = {0};
  az_span dst = AZ_SPAN_FROM_BUFFER(buff);
  az_span out;
  enum az_result_core rc = az_span_copy(dst, az_span_empty(), &out);
  ASSERT_EQ(AZ_OK, rc);
  ASSERT(az_span_is_content_equal(out, dst));

  PASS();
}

TEST test_az_span_is_valid(void) {
  const az_span empty_span = az_span_empty();

  ASSERT(_az_span_is_valid(empty_span, 0, true));
  ASSERT(!(_az_span_is_valid(empty_span, 0, false)));
  ASSERT(!(_az_span_is_valid(empty_span, 1, true)));
  ASSERT(!(_az_span_is_valid(empty_span, 1, false)));
  ASSERT(!(_az_span_is_valid(empty_span, (size_t)-1, true)));
  ASSERT(!(_az_span_is_valid(empty_span, (size_t)-1, false)));

  ASSERT(_az_span_is_valid(empty_span, 0, true));
  ASSERT(!(_az_span_is_valid(empty_span, 0, false)));
  ASSERT(!(_az_span_is_valid(empty_span, 1, true)));
  ASSERT(!(_az_span_is_valid(empty_span, 1, false)));
  ASSERT(!(_az_span_is_valid(empty_span, (size_t)-1, true)));
  ASSERT(!(_az_span_is_valid(empty_span, (size_t)-1, false)));

  ASSERT(_az_span_is_valid(AZ_SPAN_FROM_STR(""), 0, true));
  ASSERT(_az_span_is_valid(AZ_SPAN_FROM_STR(""), 0, false));
  ASSERT(!(_az_span_is_valid(AZ_SPAN_FROM_STR(""), 1, true)));
  ASSERT(!(_az_span_is_valid(AZ_SPAN_FROM_STR(""), 1, false)));
  ASSERT(!(_az_span_is_valid(AZ_SPAN_FROM_STR(""), (size_t)-1, true)));
  ASSERT(!(_az_span_is_valid(AZ_SPAN_FROM_STR(""), (size_t)-1, false)));

  ASSERT(_az_span_is_valid(AZ_SPAN_FROM_STR("Hello"), 0, true));
  ASSERT(_az_span_is_valid(AZ_SPAN_FROM_STR("Hello"), 0, false));
  ASSERT(_az_span_is_valid(AZ_SPAN_FROM_STR("Hello"), 1, true));
  ASSERT(_az_span_is_valid(AZ_SPAN_FROM_STR("Hello"), 1, false));
  ASSERT(_az_span_is_valid(AZ_SPAN_FROM_STR("Hello"), 5, true));
  ASSERT(_az_span_is_valid(AZ_SPAN_FROM_STR("Hello"), 5, false));
  ASSERT(!(_az_span_is_valid(AZ_SPAN_FROM_STR("Hello"), 6, true)));
  ASSERT(!(_az_span_is_valid(AZ_SPAN_FROM_STR("Hello"), 6, false)));
  ASSERT(!(_az_span_is_valid(AZ_SPAN_FROM_STR("Hello"), (size_t)-1, true)));
  ASSERT(!(_az_span_is_valid(AZ_SPAN_FROM_STR("Hello"), (size_t)-1, false)));

  {
    uint8_t *const max_ptr = (uint8_t *)~0;
    ASSERT(_az_span_is_valid(az_span_create(max_ptr, 0), 0, false));
    ASSERT(_az_span_is_valid(az_span_create(max_ptr, 0), 0, true));

    ASSERT(!(_az_span_is_valid(az_span_create(max_ptr, 1), 0, false)));
    ASSERT(!(_az_span_is_valid(az_span_create(max_ptr, 1), 0, true)));

    ASSERT(_az_span_is_valid(az_span_create(max_ptr - 1, 1), 0, false));
    ASSERT(_az_span_is_valid(az_span_create(max_ptr - 1, 1), 0, true));

    ASSERT(!(_az_span_is_valid(az_span_create(max_ptr - 1, 2), 0, false)));
    ASSERT(!(_az_span_is_valid(az_span_create(max_ptr - 1, 2), 0, true)));

    ASSERT(
        !(_az_span_is_valid(az_span_create(max_ptr - 1, INT32_MAX), 0, false)));
    ASSERT(
        !(_az_span_is_valid(az_span_create(max_ptr - 1, INT32_MAX), 0, true)));

    ASSERT(_az_span_is_valid(az_span_create(max_ptr - INT32_MAX, INT32_MAX), 0,
                             false));
    ASSERT(_az_span_is_valid(az_span_create(max_ptr - INT32_MAX, INT32_MAX), 0,
                             true));
  }

  {
    az_span bad_null_span;
    bad_null_span._internal.ptr = NULL;
    bad_null_span._internal.size = 5;
    ASSERT(!_az_span_is_valid(bad_null_span, 0, true));
  }

  PASS();
}

TEST test_az_span_overlap(void) {
  volatile uintptr_t ptr0 = 0;
  volatile uintptr_t ptr5 = 5;
  volatile uintptr_t ptr10 = 10;
  volatile uintptr_t ptr12 = 12;
  volatile uintptr_t ptr15 = 15;
  volatile uintptr_t ptr20 = 20;
  volatile uintptr_t ptr30 = 30;
  uint8_t *p0;
  uint8_t *p5;
  uint8_t *p10;
  uint8_t *p12;
  uint8_t *p15;
  uint8_t *p20;
  uint8_t *p30;

  p0 = (uint8_t *)ptr0;
  p5 = (uint8_t *)ptr5;
  p10 = (uint8_t *)ptr10;
  p12 = (uint8_t *)ptr12;
  p15 = (uint8_t *)ptr15;
  p20 = (uint8_t *)ptr20;
  p30 = (uint8_t *)ptr30;

  ASSERT(!(_az_span_overlap(az_span_create(p0, 10), az_span_create(p20, 10))));
  ASSERT(!(_az_span_overlap(az_span_create(p10, 10), az_span_create(p0, 10))));
  ASSERT(!(_az_span_overlap(az_span_create(p0, 10), az_span_create(p0, 10))));

  ASSERT(!(_az_span_overlap(az_span_create(p10, 10), az_span_create(p30, 10))));
  ASSERT(!(_az_span_overlap(az_span_create(p30, 10), az_span_create(p10, 10))));

  ASSERT(!(_az_span_overlap(az_span_create(p10, 10), az_span_create(p20, 10))));
  ASSERT(!(_az_span_overlap(az_span_create(p20, 10), az_span_create(p10, 10))));

  ASSERT(!(_az_span_overlap(az_span_create(p10, 0), az_span_create(p10, 0))));

  ASSERT(_az_span_overlap(az_span_create(p10, 10), az_span_create(p15, 0)));
  ASSERT(_az_span_overlap(az_span_create(p15, 0), az_span_create(p10, 10)));

  ASSERT(_az_span_overlap(az_span_create(p10, 10), az_span_create(p10, 15)));
  ASSERT(_az_span_overlap(az_span_create(p10, 15), az_span_create(p10, 10)));

  ASSERT(_az_span_overlap(az_span_create(p15, 10), az_span_create(p10, 15)));
  ASSERT(_az_span_overlap(az_span_create(p10, 15), az_span_create(p15, 10)));

  ASSERT(_az_span_overlap(az_span_create(p10, 10), az_span_create(p5, 10)));
  ASSERT(_az_span_overlap(az_span_create(p5, 10), az_span_create(p10, 10)));

  ASSERT(_az_span_overlap(az_span_create(p10, 10), az_span_create(p10, 10)));

  ASSERT(_az_span_overlap(az_span_create(p10, 10), az_span_create(p15, 10)));
  ASSERT(_az_span_overlap(az_span_create(p15, 10), az_span_create(p10, 10)));

  ASSERT(_az_span_overlap(az_span_create(p10, 10), az_span_create(p12, 5)));
  ASSERT(_az_span_overlap(az_span_create(p12, 5), az_span_create(p10, 10)));
  PASS();
}

TEST az_span_trim(void) {
  az_span source = _az_span_trim_whitespace(AZ_SPAN_FROM_STR("   abc   "));
  ASSERT(az_span_is_content_equal(source, AZ_SPAN_FROM_STR("abc")));

  PASS();
}

TEST az_span_trim_left(void) {
  az_span source =
      _az_span_trim_whitespace_from_start(AZ_SPAN_FROM_STR("   abc   "));
  ASSERT(az_span_is_content_equal(source, AZ_SPAN_FROM_STR("abc   ")));

  PASS();
}

TEST az_span_trim_right(void) {
  az_span source =
      _az_span_trim_whitespace_from_end(AZ_SPAN_FROM_STR("   abc   "));
  ASSERT(az_span_is_content_equal(source, AZ_SPAN_FROM_STR("   abc")));

  PASS();
}

TEST az_span_trim_all_whitespace(void) {
  az_span source = _az_span_trim_whitespace(AZ_SPAN_FROM_STR("\t\n\r       "));
  ASSERT_EQ(0, az_span_size(source));

  PASS();
}

TEST az_span_trim_none(void) {
  az_span source = _az_span_trim_whitespace(AZ_SPAN_FROM_STR("abc"));
  ASSERT(az_span_is_content_equal(source, AZ_SPAN_FROM_STR("abc")));

  PASS();
}

TEST az_span_trim_spaced(void) {
  az_span source =
      _az_span_trim_whitespace(AZ_SPAN_FROM_STR("\ta\n b     c    "));
  ASSERT(az_span_is_content_equal(source, AZ_SPAN_FROM_STR("a\n b     c")));

  PASS();
}

TEST az_span_trim_zero(void) {
  az_span source = _az_span_trim_whitespace(AZ_SPAN_FROM_STR(""));
  ASSERT(az_span_is_content_equal(source, AZ_SPAN_FROM_STR("")));

  PASS();
}

TEST az_span_trim_null(void) {
  az_span source = _az_span_trim_whitespace(az_span_empty());
  ASSERT_EQ(0, az_span_size(source));

  PASS();
}

TEST az_span_trim_start(void) {
  az_span source = _az_span_trim_whitespace_from_start(az_span_empty());
  ASSERT_EQ(0, az_span_size(source));

  PASS();
}

TEST az_span_trim_end(void) {
  az_span source =
      _az_span_trim_whitespace_from_end(AZ_SPAN_FROM_STR("\ta\n b     c    "));
  ASSERT(az_span_is_content_equal(source, AZ_SPAN_FROM_STR("\ta\n b     c")));

  PASS();
}

TEST az_span_trim_unicode(void) {
  az_span source = _az_span_trim_whitespace_from_end(
      AZ_SPAN_FROM_STR("  \\U+00A0a\n b     c\\U+2028    "));
  ASSERT(az_span_is_content_equal(
      source, AZ_SPAN_FROM_STR("  \\U+00A0a\n b     c\\U+2028")));

  PASS();
}

TEST az_span_trim_two_calls(void) {
  az_span source =
      _az_span_trim_whitespace_from_start(_az_span_trim_whitespace_from_end(
          AZ_SPAN_FROM_STR("  \\U+00A0a\n b     c\\U+2028    ")));
  ASSERT(az_span_is_content_equal(
      source, AZ_SPAN_FROM_STR("\\U+00A0a\n b     c\\U+2028")));

  PASS();
}

TEST az_span_trim_two_calls_inverse(void) {
  az_span source =
      _az_span_trim_whitespace_from_end(_az_span_trim_whitespace_from_start(
          AZ_SPAN_FROM_STR("  \\U+00A0a\n b     c\\U+2028    ")));
  ASSERT(az_span_is_content_equal(
      source, AZ_SPAN_FROM_STR("\\U+00A0a\n b     c\\U+2028")));

  PASS();
}

TEST az_span_trim_repeat_calls(void) {
  az_span source = _az_span_trim_whitespace_from_end(
      _az_span_trim_whitespace_from_start(AZ_SPAN_FROM_STR("  1234    ")));
  source = _az_span_trim_whitespace(source);
  source = _az_span_trim_whitespace(source);
  source = _az_span_trim_whitespace(source);
  ASSERT(az_span_is_content_equal(source, AZ_SPAN_FROM_STR("1234")));

  PASS();
}

TEST test_az_span_token_success(void) {
  az_span span = AZ_SPAN_FROM_STR("abcdefgabcdefgabcdefg");
  az_span delim = AZ_SPAN_FROM_STR("abc");
  az_span token;
  az_span out_span;
  size_t index = 0;

  /* token: "" */
  ASSERT_EQ(AZ_OK, _az_span_token(span, delim, &out_span, &index, &token));
  ASSERT_EQ(0, index);
  ASSERT(NULL != az_span_ptr(token));
  ASSERT(az_span_size(token) == 0);
  ASSERT(az_span_ptr(out_span) == (az_span_ptr(span) + az_span_size(delim)));
  ASSERT(az_span_size(out_span) == (az_span_size(span) - az_span_size(delim)));

  /* token: "defg" (span+3) */
  span = out_span;

  ASSERT_EQ(AZ_OK, _az_span_token(span, delim, &out_span, &index, &token));
  ASSERT_EQ(4, index);
  ASSERT(az_span_ptr(token) == az_span_ptr(span));
  ASSERT_EQ(4, az_span_size(token));
  ASSERT(az_span_ptr(out_span) ==
         (az_span_ptr(span) + az_span_size(token) + az_span_size(delim)));
  ASSERT(az_span_size(out_span) ==
         (az_span_size(span) - az_span_size(token) - az_span_size(delim)));

  /* token: "defg" (span+10) */
  span = out_span;

  ASSERT_EQ(AZ_OK, _az_span_token(span, delim, &out_span, &index, &token));
  ASSERT_EQ(4, index);
  ASSERT(az_span_ptr(token) == az_span_ptr(span));
  ASSERT_EQ(4, az_span_size(token));
  ASSERT(az_span_ptr(out_span) ==
         (az_span_ptr(span) + az_span_size(token) + az_span_size(delim)));
  ASSERT(az_span_size(out_span) ==
         (az_span_size(span) - az_span_size(token) - az_span_size(delim)));

  /* token: "defg" (span+17) */
  span = out_span;

  ASSERT_EQ(AZ_OK, _az_span_token(span, delim, &out_span, &index, &token));
  ASSERT_EQ(FAIL_SIZE_T_VAL, index);
  ASSERT(az_span_ptr(token) == az_span_ptr(span));
  ASSERT_EQ(4, az_span_size(token));
  ASSERT(az_span_size(out_span) == 0);
  PASS();
}

TEST az_span_u64toa_test(void) {
  uint8_t buffer[100];
  az_span b_span = AZ_SPAN_FROM_BUFFER(buffer);
  az_span remainder;
  size_t size_before_write = az_span_size(b_span);
  uint64_t number = ((((uint64_t)0xAB54A98C) << 32) | 0xEB1F0AD2);
  az_span number_str = AZ_SPAN_FROM_STR("12345678901234567890");
  uint64_t reverse;

  ASSERT_EQ(AZ_OK, az_span_u64toa(b_span, number, &remainder));
  ASSERT_EQ(az_span_size(b_span), size_before_write);
  ASSERT_EQ(size_before_write - 20, az_span_size(remainder));

  b_span = az_span_create(az_span_ptr(b_span),
                          az_span_size(b_span) - az_span_size(remainder));

  ASSERT(az_span_is_content_equal(b_span, number_str));

  reverse = 0;
  ASSERT_EQ(AZ_OK, az_span_atou64(b_span, &reverse));
  ASSERT_EQ(number, reverse);

  /* Test zero */
  b_span = AZ_SPAN_FROM_BUFFER(buffer);
  ASSERT_EQ(AZ_OK, az_span_u64toa(b_span, 0, &remainder));
  ASSERT_EQ(az_span_size(b_span) - 1, az_span_size(remainder));
  ASSERT(az_span_ptr(b_span)[0] == '0');

  /* Test insufficient space */
  b_span = az_span_create(buffer, 0);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_u64toa(b_span, 0, &remainder));
  ASSERT_EQ(0, az_span_size(remainder));
  b_span = az_span_create(buffer, 1);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_u64toa(b_span, 12, &remainder));
  ASSERT_EQ(1, az_span_size(remainder));
  buffer[0] = 'X';
  buffer[1] = 'X';
  remainder = az_span_empty();
  b_span = az_span_create(buffer, 2);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_u64toa(b_span, 123, &remainder));
  ASSERT_EQ(2, az_span_size(remainder));
  ASSERT_EQ('X', buffer[0]);
  ASSERT_EQ('X', buffer[1]);

  PASS();
}

TEST az_span_char_checks_test(void) {
  ASSERT(uint8_t_isalnum('a'));
  ASSERT(uint8_t_isalnum('Z'));
  ASSERT(uint8_t_isalnum('5'));
  ASSERT(!uint8_t_isalnum('!'));

  ASSERT(az_span_isalnum(AZ_SPAN_FROM_STR("abc012XYZ")));
  ASSERT(!az_span_isalnum(AZ_SPAN_FROM_STR("abc-012")));

  ASSERT(uint8_t_isalpha('g'));
  ASSERT(!uint8_t_isalpha('3'));

  ASSERT(az_span_isalpha(AZ_SPAN_FROM_STR("OnlyLetters")));
  ASSERT(!az_span_isalpha(AZ_SPAN_FROM_STR("Letters and Spaces")));

  ASSERT(uint8_t_isblank(' '));
  ASSERT(uint8_t_isblank('\t'));
  ASSERT(!uint8_t_isblank('\n'));

  ASSERT(az_span_isblank(AZ_SPAN_FROM_STR(" \t  ")));
  ASSERT(!az_span_isblank(AZ_SPAN_FROM_STR("  \n ")));

  ASSERT(uint8_t_isdigit('7'));
  ASSERT(!uint8_t_isdigit('a'));

  ASSERT(az_span_isdigit(AZ_SPAN_FROM_STR("1234567890")));
  ASSERT(!az_span_isdigit(AZ_SPAN_FROM_STR("123.45")));

  ASSERT(uint8_t_islower('m'));
  ASSERT(!uint8_t_islower('M'));

  ASSERT(az_span_islower(AZ_SPAN_FROM_STR("alllower")));
  ASSERT(!az_span_islower(AZ_SPAN_FROM_STR("NotAllLower")));

  ASSERT(uint8_t_isupper('P'));
  ASSERT(!uint8_t_isupper('p'));

  ASSERT(az_span_isupper(AZ_SPAN_FROM_STR("ALLUPPER")));
  ASSERT(!az_span_isupper(AZ_SPAN_FROM_STR("NotAllUpper")));

  PASS();
}

TEST az_span_url_encode_test(void) {
  az_span const source = AZ_SPAN_FROM_STR("Hello World! & @ 09-._~");
  size_t encoded_len;
  enum az_result_core rc;
  uint8_t buffer[100];
  az_span const destination = az_span_create(buffer, sizeof(buffer));
  ptrdiff_t out_len = 0;

  rc = _az_span_url_encode_calc_length(source, &encoded_len);
  ASSERT_EQ(AZ_OK, rc);

  ASSERT_EQ(AZ_OK, _az_span_url_encode(destination, source, &out_len));
  ASSERT_EQ((ptrdiff_t)encoded_len, out_len);

  {
    az_span const result = az_span_create(buffer, (size_t)out_len);
    ASSERT(az_span_is_content_equal(
        result, AZ_SPAN_FROM_STR("Hello%20World%21%20%26%20%40%2009-._~")));
  }

  /* High bytes (>= 0xA0) with uppercase hex A..F in both nibbles */
  {
    uint8_t high_src_buf[3];
    az_span high_src;
    high_src_buf[0] = 0xC3U;
    high_src_buf[1] = 0xA9U;
    high_src_buf[2] = 0x0FU;
    high_src = az_span_create(high_src_buf, sizeof(high_src_buf));
    ASSERT_EQ(AZ_OK, _az_span_url_encode_calc_length(high_src, &encoded_len));
    ASSERT_EQ(9, encoded_len);
    ASSERT_EQ(AZ_OK, _az_span_url_encode(destination, high_src, &out_len));
    ASSERT_EQ(9, out_len);
    ASSERT(az_span_is_content_equal(az_span_create(buffer, (size_t)out_len),
                                    AZ_SPAN_FROM_STR("%C3%A9%0F")));
  }

  /* Destination size 3 >= source size 2 (" a"), but " " takes 3 bytes so 'a'
   * triggers written >= dest_size and scrubs partial bytes */
  memset(buffer, 'X', 4);
  out_len = 99;
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            _az_span_url_encode(az_span_create(buffer, 3),
                                AZ_SPAN_FROM_STR(" a"), &out_len));
  ASSERT_EQ(0, out_len);
  ASSERT_EQ(0, buffer[0]);
  ASSERT_EQ(0, buffer[1]);
  ASSERT_EQ(0, buffer[2]);
  ASSERT_EQ('X', buffer[3]);

  PASS();
}

TEST az_span_printf_test(void) {
  int n = 0;
  uint8_t ctrl_buf[2];
  az_span ctrl_span;

  /* Test NULL format */
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf(NULL));

  /* Test trailing percent */
  ASSERT_EQ(AZ_OK, az_span_printf((const uint8_t *)"%"));

  /* Test regular string with no percent */
  ASSERT_EQ(AZ_OK, az_span_printf((const uint8_t *)"Testing az_span_printf: "));

  /* Test all specifiers */
  ASSERT_EQ(AZ_OK, az_span_printf(
                       (const uint8_t *)"%c %d %i %o %u %x %X %e %E %f %F %g "
                                        "%G %a %A %p %s %S %Z %% %n %y\n",
                       'A', 1, 2, 8u, 10u, 0xa, 0xA, 1.0, 1.0, 1.0, 1.0, 1.0,
                       1.0, 1.0, 1.0, (void *)NULL, "s", "S", "Z", &n));

  /* Test %Q with quotes, backslash, single quote, and regular chars */
  ASSERT_EQ(AZ_OK, az_span_printf((const uint8_t *)"%Q\n",
                                  AZ_SPAN_FROM_STR("\"\\\t\n\r\'abc")));

  ctrl_buf[0] = 1;
  ctrl_buf[1] = 127;
  ctrl_span = az_span_create(ctrl_buf, sizeof(ctrl_buf));
  ASSERT_EQ(AZ_OK, az_span_printf((const uint8_t *)"%Q\n", ctrl_span));

  PASS();
}

TEST az_result_helpers_test(void) {
  ASSERT(az_result_failed(AZ_ERROR_NOT_ENOUGH_SPACE));
  ASSERT(!az_result_failed(AZ_OK));
  ASSERT(az_result_succeeded(AZ_OK));
  ASSERT(!az_result_succeeded(AZ_ERROR_NOT_ENOUGH_SPACE));
  PASS();
}

SUITE(az_core_result_suite) { RUN_TEST(az_result_helpers_test); }

#ifndef AZ_NO_PRECONDITION_CHECKING
static int g_precondition_failed_called = 0;
static az_precondition_failed_fn g_saved_precondition_callback = NULL;
static void test_precondition_failed_callback(void) {
  g_precondition_failed_called++;
}

TEST az_precondition_callback_test(void) {
  volatile int zero = 0;
  volatile int one = 1;
  volatile int another_one = 1;
  az_precondition_failed_fn original = az_precondition_failed_get_callback();
  az_precondition_failed_set_callback(test_precondition_failed_callback);

  g_precondition_failed_called = 0;
  _az_PRECONDITION(one == zero);
  ASSERT_EQ(1, g_precondition_failed_called);

  _az_PRECONDITION(one == another_one);
  ASSERT_EQ(1, g_precondition_failed_called);

  {
    char buf[10];
    az_span src = AZ_SPAN_FROM_STR("test");
    ASSERT_EQ(AZ_OK, az_span_to_str(buf, 0, src));
  }

  /* Trigger the overlap precondition to hit branches in _az_span_overlap */
  {
    uint8_t buffer[10] = {0};
    az_span dest = AZ_SPAN_FROM_BUFFER(buffer);
    az_span src = az_span_create(buffer + 2, 5);
    ptrdiff_t out_len;
    enum az_result_core rc;
    rc = _az_span_url_encode(dest, src, &out_len);
    ASSERT_EQ(AZ_OK, rc);
    printf("called = %d\n", g_precondition_failed_called);
    ASSERT_EQ(2, g_precondition_failed_called);
    rc = _az_span_url_encode(src, dest, &out_len);
    ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, rc);
    ASSERT_EQ(3, g_precondition_failed_called);
  }

  {
    az_span empty_created = az_span_create(NULL, 0);
    az_span invalid_span = az_span_create(NULL, 10);
    ASSERT_EQ(0, az_span_size(empty_created));
    ASSERT_EQ(10, az_span_size(invalid_span));
    ASSERT_EQ(4, g_precondition_failed_called);
  }

  az_precondition_failed_set_callback(original);
  PASS();
}

static jmp_buf g_precondition_jmp;
static volatile int g_precondition_expected = 0;
static volatile enum az_result_core g_precondition_rc = AZ_OK;
static volatile az_span g_precondition_span;

static void test_precondition_failed_callback_jmp(void) {
  if (g_precondition_expected) {
    longjmp(g_precondition_jmp, 1);
  }
}

#define ASSERT_PRECONDITION_FAIL(expr)                                         \
  do {                                                                         \
    g_precondition_expected = 1;                                               \
    if (setjmp(g_precondition_jmp) == 0) {                                     \
      g_precondition_rc = (expr);                                              \
      g_precondition_expected = 0;                                             \
      FAIL();                                                                  \
    }                                                                          \
    g_precondition_expected = 0;                                               \
  } while ((void)0, 0)

#define ASSERT_PRECONDITION_FAIL_SPAN(expr)                                    \
  do {                                                                         \
    g_precondition_expected = 1;                                               \
    if (setjmp(g_precondition_jmp) == 0) {                                     \
      g_precondition_span = (expr);                                            \
      g_precondition_expected = 0;                                             \
      FAIL();                                                                  \
    }                                                                          \
    g_precondition_expected = 0;                                               \
  } while ((void)0, 0)

TEST test_preconditions_coverage(void) {
  az_precondition_failed_fn original;
  az_span bad_span;
  az_span valid_span;
  az_span huge_span;
  az_span out_span;
  az_span rem;
  az_span tok;
  uint64_t u64 = 0;
  uint32_t u32 = 0;
  int64_t i64 = 0;
  int32_t i32 = 0;
  double d = 0;
  size_t len = 0;
  size_t idx = 0;
  ptrdiff_t url_out_len = 0;
  uint8_t buf[128];
  char cbuf[128];

  bad_span._internal.ptr = NULL;
  bad_span._internal.size = 10;
  valid_span = AZ_SPAN_FROM_STR("valid");
  huge_span = az_span_create(buf, 101);
  original = az_precondition_failed_get_callback();
  az_precondition_failed_set_callback(test_precondition_failed_callback_jmp);

  /* az_span_create preconditions */
  ASSERT_PRECONDITION_FAIL_SPAN(az_span_create(NULL, 10));

  /* az_span_slice preconditions */
  ASSERT_PRECONDITION_FAIL_SPAN(az_span_slice(bad_span, 0, 0));
  ASSERT_PRECONDITION_FAIL_SPAN(az_span_slice(valid_span, 0, 100));
  ASSERT_PRECONDITION_FAIL_SPAN(az_span_slice(valid_span, 2, 1));

  /* az_span_atou64 preconditions */
  ASSERT_PRECONDITION_FAIL(az_span_atou64(bad_span, &u64));
  ASSERT_PRECONDITION_FAIL(az_span_atou64(valid_span, NULL));

  /* az_span_atou32 preconditions */
  ASSERT_PRECONDITION_FAIL(az_span_atou32(bad_span, &u32));
  ASSERT_PRECONDITION_FAIL(az_span_atou32(valid_span, NULL));

  /* az_span_atoi64 preconditions */
  ASSERT_PRECONDITION_FAIL(az_span_atoi64(bad_span, &i64));
  ASSERT_PRECONDITION_FAIL(az_span_atoi64(valid_span, NULL));

  /* az_span_atoi32 preconditions */
  ASSERT_PRECONDITION_FAIL(az_span_atoi32(bad_span, &i32));
  ASSERT_PRECONDITION_FAIL(az_span_atoi32(valid_span, NULL));

  /* az_span_atod preconditions */
  ASSERT_PRECONDITION_FAIL(az_span_atod(bad_span, &d));
  ASSERT_PRECONDITION_FAIL(az_span_atod(valid_span, NULL));
  ASSERT_PRECONDITION_FAIL(az_span_atod(huge_span, &d));

  /* az_span_copy preconditions */
  ASSERT_PRECONDITION_FAIL(az_span_copy(bad_span, valid_span, &out_span));
  ASSERT_PRECONDITION_FAIL(az_span_copy(valid_span, valid_span, NULL));

  /* az_span_copy_u8 preconditions */
  ASSERT_PRECONDITION_FAIL(az_span_copy_u8(bad_span, 'a', &out_span));
  ASSERT_PRECONDITION_FAIL(az_span_copy_u8(valid_span, 'a', NULL));

  /* az_span_to_str preconditions */
  ASSERT_PRECONDITION_FAIL(az_span_to_str(NULL, 10, valid_span));
  ASSERT_PRECONDITION_FAIL(az_span_to_str(cbuf, 10, az_span_empty()));
  ASSERT_EQ(AZ_OK, az_span_to_str(cbuf, sizeof(cbuf), valid_span));

  /* az_span_u64toa preconditions */
  ASSERT_PRECONDITION_FAIL(az_span_u64toa(bad_span, 123, &out_span));
  ASSERT_PRECONDITION_FAIL(az_span_u64toa(valid_span, 123, NULL));

  /* az_span_i64toa preconditions */
  ASSERT_PRECONDITION_FAIL(az_span_i64toa(bad_span, 123, &out_span));
  ASSERT_PRECONDITION_FAIL(az_span_i64toa(valid_span, 123, NULL));

  /* az_span_u32toa preconditions */
  ASSERT_PRECONDITION_FAIL(az_span_u32toa(bad_span, 123, &out_span));
  ASSERT_PRECONDITION_FAIL(az_span_u32toa(valid_span, 123, NULL));

  /* az_span_i32toa preconditions */
  ASSERT_PRECONDITION_FAIL(az_span_i32toa(bad_span, 123, &out_span));
  ASSERT_PRECONDITION_FAIL(az_span_i32toa(valid_span, 123, NULL));

  /* az_span_dtoa preconditions */
  ASSERT_PRECONDITION_FAIL(az_span_dtoa(bad_span, 1.23, 2, &out_span));
  ASSERT_PRECONDITION_FAIL(az_span_dtoa(valid_span, 1.23, 2, NULL));

  /* _az_span_url_encode_calc_length preconditions */
  ASSERT_PRECONDITION_FAIL(_az_span_url_encode_calc_length(bad_span, &len));
  ASSERT_PRECONDITION_FAIL(_az_span_url_encode_calc_length(valid_span, NULL));
  ASSERT_PRECONDITION_FAIL(_az_span_url_encode_calc_length(
      az_span_create(buf, (size_t)INT32_MAX), &len));
  ASSERT_EQ(AZ_OK, _az_span_url_encode_calc_length(valid_span, &len));

  /* _az_span_url_encode preconditions */
  ASSERT_PRECONDITION_FAIL(_az_span_url_encode(valid_span, valid_span, NULL));
  ASSERT_PRECONDITION_FAIL(
      _az_span_url_encode(valid_span, bad_span, &url_out_len));
  ASSERT_PRECONDITION_FAIL(
      _az_span_url_encode(bad_span, valid_span, &url_out_len));
  ASSERT_PRECONDITION_FAIL(_az_span_url_encode(
      az_span_create(buf, 10), az_span_create(buf + 2, 5), &url_out_len));
  ASSERT_PRECONDITION_FAIL(_az_span_url_encode(
      az_span_create(buf + 2, 10), az_span_create(buf, 5), &url_out_len));
  ASSERT_EQ(AZ_OK,
            _az_span_url_encode(az_span_create(buf, 20),
                                az_span_create(buf + 50, 5), &url_out_len));
  ASSERT_EQ(AZ_OK, _az_span_url_encode(az_span_create(buf + 50, 20),
                                       az_span_create(buf, 5), &url_out_len));
  ASSERT_EQ(AZ_OK, _az_span_url_encode(az_span_create(buf, 20), az_span_empty(),
                                       &url_out_len));
  ASSERT_EQ(0, url_out_len);

  /* _az_span_token preconditions */
  ASSERT_PRECONDITION_FAIL(
      _az_span_token(bad_span, valid_span, &rem, &idx, &tok));
  ASSERT_PRECONDITION_FAIL(
      _az_span_token(valid_span, az_span_empty(), &rem, &idx, &tok));
  ASSERT_PRECONDITION_FAIL(
      _az_span_token(valid_span, valid_span, NULL, &idx, &tok));
  ASSERT_PRECONDITION_FAIL(
      _az_span_token(valid_span, valid_span, &rem, &idx, NULL));

  test_precondition_failed_callback_jmp();

  az_precondition_failed_set_callback(original);
  PASS();
}

static void precondition_setup_cb(void *data) {
  *(int *)data = 0;
  g_precondition_expected = 0;
  g_saved_precondition_callback = az_precondition_failed_get_callback();
}

static void precondition_teardown_cb(void *data) {
  *(int *)data = 0;
  g_precondition_expected = 0;
  az_precondition_failed_set_callback(g_saved_precondition_callback);
}
#endif

SUITE(az_core_precondition_suite) {
#ifndef AZ_NO_PRECONDITION_CHECKING
  SET_SETUP(precondition_setup_cb, &g_precondition_failed_called);
  SET_TEARDOWN(precondition_teardown_cb, &g_precondition_failed_called);
  RUN_TEST(az_precondition_callback_test);
  RUN_TEST(test_preconditions_coverage);
#endif
}

TEST az_hex_helpers_test(void) {
  ASSERT_EQ('0', _az_number_to_upper_hex(0));
  ASSERT_EQ('9', _az_number_to_upper_hex(9));
  ASSERT_EQ('A', _az_number_to_upper_hex(10));
  ASSERT_EQ('F', _az_number_to_upper_hex(15));
  PASS();
}

TEST az_span_internal_helpers_test(void) {
  az_span s1 = AZ_SPAN_FROM_STR("abc");
  az_span s2 = az_span_slice_to_end(s1, 1);
  ASSERT_EQ(1, _az_span_diff(s2, s1));

  ASSERT_EQ(AZ_ERROR_ARG, c_str_span_log_debug(NULL));
  ASSERT_EQ(AZ_OK, c_str_span_log_debug("test"));

#ifndef AZ_NO_PRECONDITION_CHECKING
  {
    az_span s3 = AZ_SPAN_FROM_STR("xyz");
    az_precondition_failed_fn original = az_precondition_failed_get_callback();
    size_t diff;
    int called;
    az_precondition_failed_set_callback(test_precondition_failed_callback);
    g_precondition_failed_called = 0;
    diff = _az_span_diff(s3, s1);
    called = g_precondition_failed_called;
    az_precondition_failed_set_callback(original);
    ASSERT_EQ(0, diff);
    ASSERT_EQ(1, called);
  }
#endif

  ASSERT(
      az_result_succeeded(_az_is_expected_span(&s1, AZ_SPAN_FROM_STR("abc"))));
  ASSERT(az_result_failed(_az_is_expected_span(&s1, AZ_SPAN_FROM_STR("abd"))));

  PASS();
}

SUITE(az_core_internal_suite) {
#ifndef AZ_NO_PRECONDITION_CHECKING
  SET_SETUP(precondition_setup_cb, &g_precondition_failed_called);
  SET_TEARDOWN(precondition_teardown_cb, &g_precondition_failed_called);
#endif
  RUN_TEST(az_hex_helpers_test);
  RUN_TEST(az_span_internal_helpers_test);
}

SUITE(az_core_span_suite) {
  RUN_TEST(az_span_url_encode_test);
  RUN_TEST(az_span_printf_test);
  RUN_TEST(az_span_u64toa_test);
  RUN_TEST(az_span_char_checks_test);
  RUN_TEST(az_span_slice_to_end_test);
  RUN_TEST(test_az_span_getters);
  RUN_TEST(az_single_char_ascii_lower_test);
  RUN_TEST(az_span_to_lower_test);
  RUN_TEST(az_span_to_str_test);
  RUN_TEST(test_az_span_is_content_equal);
  RUN_TEST(az_span_find_beginning_success);
  RUN_TEST(az_span_find_middle_success);
  RUN_TEST(az_span_find_end_success);
  RUN_TEST(az_span_find_source_target_identical_success);
  RUN_TEST(az_span_find_not_found_fail);
  RUN_TEST(az_span_find_error_cases_fail);
  RUN_TEST(az_span_find_target_longer_than_source_fails);
  RUN_TEST(az_span_find_target_overlap_continuation_of_source_fails);
  RUN_TEST(az_span_find_target_more_chars_than_prefix_of_source_fails);
  RUN_TEST(az_span_find_overlapping_target_success);
  RUN_TEST(az_span_find_embedded_NULLs_success);
  RUN_TEST(az_span_find_capacity_checks_success);
  RUN_TEST(az_span_find_overlapping_checks_success);
  RUN_TEST(az_span_atox_return_errors);
  RUN_TEST(az_span_atou32_test);
  RUN_TEST(az_span_atoi32_test);
  RUN_TEST(az_span_atou64_test);
  RUN_TEST(az_span_atoi64_test);
  RUN_TEST(test_az_isfinite);
  RUN_TEST(az_span_atod_test);
  RUN_TEST(az_span_atod_non_finite_not_allowed);
  RUN_TEST(az_span_ato_number_whitespace_or_invalid_not_allowed);
  RUN_TEST(az_span_ato_number_no_out_of_bounds_reads);
  RUN_TEST(az_span_i64toa_negative_number_test);
  RUN_TEST(az_span_i64toa_test);
  RUN_TEST(az_span_test_macro_only_allows_byte_buffers);
  RUN_TEST(az_span_create_from_str_succeeds);
  RUN_TEST(az_span_create_from_literal_and_const_succeeds);
  RUN_TEST(az_span_copy_uint8_succeeds);
  RUN_TEST(az_span_i32toa_succeeds);
  RUN_TEST(az_span_i32toa_negative_succeeds);
  RUN_TEST(az_span_i32toa_max_int_succeeds);
  RUN_TEST(az_span_i32toa_zero_succeeds);
  RUN_TEST(az_span_i32toa_overflow_fails);
  RUN_TEST(az_span_u32toa_succeeds);
  RUN_TEST(az_span_u32toa_zero_succeeds);
  RUN_TEST(az_span_u32toa_max_uint_succeeds);
  RUN_TEST(az_span_u32toa_overflow_fails);
  RUN_TEST(az_span_dtoa_succeeds);
  RUN_TEST(az_span_dtoa_overflow_fails);
  RUN_TEST(az_span_dtoa_too_large);
  RUN_TEST(az_span_copy_empty);
  RUN_TEST(test_az_span_is_valid);
  RUN_TEST(test_az_span_overlap);
  RUN_TEST(az_span_trim);
  RUN_TEST(az_span_trim_left);
  RUN_TEST(az_span_trim_right);
  RUN_TEST(az_span_trim_all_whitespace);
  RUN_TEST(az_span_trim_none);
  RUN_TEST(az_span_trim_spaced);
  RUN_TEST(az_span_trim_zero);
  RUN_TEST(az_span_trim_null);
  RUN_TEST(test_az_span_token_success);
  RUN_TEST(az_span_trim_start);
  RUN_TEST(az_span_trim_end);
  RUN_TEST(az_span_trim_unicode);
  RUN_TEST(az_span_trim_two_calls);
  RUN_TEST(az_span_trim_two_calls_inverse);
  RUN_TEST(az_span_trim_repeat_calls);
}
