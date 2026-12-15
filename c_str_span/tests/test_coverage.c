/* clang-format off */
#ifndef DEBUG
#define DEBUG 1
#endif
#include "c_str_precondition_internal.h"
#include "c_str_span.h"
#include "c_str_span_internal.h"
#include "c_str_span_log.h"
#include "c_str_span_printf.h"
#include "c_str_span_private.h"

#include <greatest.h>
#include <math.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

#include "c_str_span_crt_mock.h"
/* clang-format on */

TEST test_az_span_create_from_str_null(void) {
#ifndef __CYGWIN__
  {
    az_span span = az_span_create_from_str(NULL);
    ASSERT_EQ(0, az_span_size(span));
    ASSERT(az_span_ptr(span) == NULL);

    span = az_span_create_from_str_of_size(NULL, 10);
    ASSERT_EQ(0, az_span_size(span));
    ASSERT(az_span_ptr(span) == NULL);

    span = az_span_create_from_const_u8(NULL, 10);
    ASSERT_EQ(0, az_span_size(span));
    ASSERT(az_span_ptr(span) == NULL);
  }
#endif
  PASS();
}

TEST test_az_span_create_null_size_non_zero(void) {
#ifndef __CYGWIN__
  {
    /* In NO_PRECONDITION mode, az_span_create just sets the fields. */
    az_span span = az_span_create(NULL, 10);
    ASSERT_EQ(10, az_span_size(span));
    ASSERT(az_span_ptr(span) == NULL);
  }
#endif
  PASS();
}

TEST test_az_span_atox_empty(void) {
#ifndef __CYGWIN__
  uint32_t val_u32;
  int32_t val_i32;
  uint64_t val_u64;
  int64_t val_i64;
  double val_d;
  az_span empty = az_span_empty();
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR, az_span_atou32(empty, &val_u32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            az_span_atou32(AZ_SPAN_FROM_STR("+"), &val_u32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR, az_span_atou64(empty, &val_u64));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR, az_span_atoi32(empty, &val_i32));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR, az_span_atoi64(empty, &val_i64));
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR, az_span_atod(empty, &val_d));

  /* Test az_span_atod size limit > 99 */
  {
    double val_d_long;
    az_span long_span = AZ_SPAN_FROM_STR(
        "1234567890123456789012345678901234567890123456789012345678901234567890"
        "1234567890123456789012345678901234567890");
    ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR, az_span_atod(long_span, &val_d_long));
  }
#endif
  PASS();
}

TEST test_az_span_copy_small_destination(void) {
  uint8_t dest_buf[2];
  az_span dest = az_span_create(dest_buf, 2);
  az_span src = AZ_SPAN_FROM_STR("hello");
  az_span result;
  enum az_result_core rc = az_span_copy(dest, src, &result);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, rc);
  /* az_span_copy truncates if destination is too small */
  ASSERT_EQ(0, az_span_size(result));
  ASSERT_MEM_EQ("he", dest_buf, 2);

  /* Empty destination avoids NULL memmove and restores out_span */
  result = src;
  rc = az_span_copy(az_span_empty(), src, &result);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, rc);
  ASSERT_EQ(0, az_span_size(result));
  ASSERT_EQ((uint8_t *)NULL, az_span_ptr(result));
  PASS();
}

TEST test_az_span_to_str_small_buffer(void) {
  char buf[3];
  az_span src = AZ_SPAN_FROM_STR("hello");
  enum az_result_core rc = az_span_to_str(buf, 3, src);
  ASSERT_EQ(AZ_OK, rc);
  ASSERT_STR_EQ("he", buf);

  /* Test size 1 buffer (0 content bytes + null terminator) */
  buf[0] = 'X';
  rc = az_span_to_str(buf, 1, src);
  ASSERT_EQ(AZ_OK, rc);
  ASSERT_STR_EQ("", buf);

  /* Test size 0 buffer */
  rc = az_span_to_str(buf, 0, src);
  ASSERT_EQ(AZ_OK, rc);
  PASS();
}

TEST test_az_span_dtoa_special_cases(void) {
  uint8_t buf[64];
  az_span dest = az_span_create(buf, 64);
  az_span out;
  uint64_t const inf_bits = (((uint64_t)0x7FF00000) << 32);
  double d_inf;
#if defined(_MSC_VER) && !defined(__clang__)
  memcpy_s(&d_inf, sizeof(d_inf), &inf_bits, sizeof(inf_bits));
#else
  memcpy(&d_inf, &inf_bits, sizeof(d_inf));
#endif

  /* INF source returns AZ_ERROR_NOT_SUPPORTED in NO_PRECONDITION mode */
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED, az_span_dtoa(dest, d_inf, 2, &out));

  /* Fractional digits = 0 (processed as 0) */
  ASSERT_EQ(AZ_OK, az_span_dtoa(dest, 1.23, 0, &out));
  ASSERT_EQ('1', buf[0]);

  /* fractional_digits > 15 capped to 15 */
  ASSERT_EQ(AZ_OK, az_span_dtoa(dest, 0.1, 20, &out));

  /* Value too small (negative): must not write '-' or advance out */
  buf[0] = 'Z';
  out = az_span_empty();
  ASSERT_EQ(AZ_ERROR_NOT_SUPPORTED, az_span_dtoa(dest, -1e17, 2, &out));
  ASSERT_EQ('Z', buf[0]);
  ASSERT_EQ(64, az_span_size(out));

  PASS();
}

TEST test_az_span_printf_all_specifiers(void) {
  /* This test calls az_span_printf with all supported specifiers to ensure
   * coverage. */
  int n;
  az_span span = AZ_SPAN_FROM_STR("test");
  ASSERT_EQ(AZ_OK,
            az_span_printf(
                (const uint8_t *)"%c %d %i %o %u %x %X %e %E %f %F %g %G %a "
                                 "%A %p %s %S %Z %% %Q %n\n",
                'A', 123, -456, 0777, 456u, 0xabc, 0xABC, 1.23e4, 1.23E4, 1.23,
                1.23, 1.23, 1.23, 1.23, 1.23, (void *)(size_t)0xdeadbeef, "str",
                "STR", "ZTR", span, &n));

  /* Test %Q with special characters */
  ASSERT_EQ(AZ_OK, az_span_printf((const uint8_t *)"%Q\n",
                                  AZ_SPAN_FROM_STR("\"\\\t\n\r\'")));

  /* Test %Q with control characters */
  {
    uint8_t ctrl_buf[] = {1, 2, 3, 127};
    az_span ctrl_span = az_span_create(ctrl_buf, sizeof(ctrl_buf));
    ASSERT_EQ(AZ_OK, az_span_printf((const uint8_t *)"%Q\n", ctrl_span));
  }

  /* Test NULL format */
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf(NULL));

  /* Test % with no character after */
  ASSERT_EQ(AZ_OK, az_span_printf((const uint8_t *)"%"));
  ASSERT_EQ(AZ_OK, az_span_printf((const uint8_t *)"%\n"));

  /* Test default case in switch */
  ASSERT_EQ(AZ_OK, az_span_printf((const uint8_t *)"%y\n"));

  PASS();
}

TEST test_az_span_copy_u8_empty(void) {
#ifndef __CYGWIN__
  az_span dest = az_span_empty();
  az_span result;
  enum az_result_core rc = az_span_copy_u8(dest, 'a', &result);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, rc);
  ASSERT_EQ(0, az_span_size(result));
#endif
  PASS();
}

TEST test_az_span_url_encode_all_chars(void) {
  uint8_t buf[100];
  az_span dest = az_span_create(buf, 100);
  az_span src = AZ_SPAN_FROM_STR("-._~09Az !:@");
  ptrdiff_t out_len;
  size_t calc_len = 0;
  ASSERT_EQ(AZ_OK, _az_span_url_encode_calc_length(src, &calc_len));
  ASSERT_EQ(20, calc_len);
  ASSERT_EQ(AZ_OK, _az_span_url_encode(dest, src, &out_len));
  ASSERT_EQ(20, out_len);
  ASSERT_MEM_EQ("-._~09Az%20%21%3A%40", buf, 20);

  /* High bytes (>= 0xA0) and hex digits A..F in both upper and lower nibbles */
  {
    uint8_t high_bytes[3];
    az_span high_src;
    high_bytes[0] = 0xABU;
    high_bytes[1] = 0x0FU;
    high_bytes[2] = 0xF0U;
    high_src = az_span_create(high_bytes, sizeof(high_bytes));
    ASSERT_EQ(AZ_OK, _az_span_url_encode_calc_length(high_src, &calc_len));
    ASSERT_EQ(9, calc_len);
    ASSERT_EQ(AZ_OK, _az_span_url_encode(dest, high_src, &out_len));
    ASSERT_EQ(9, out_len);
    ASSERT_MEM_EQ("%AB%0F%F0", buf, 9);
  }

  /* Test small dest in url_encode.
     Destination size (2) is >= source size (2), so it passes precondition.
     But encoded "  " needs 6 bytes (2 * 3), so it should return
     AZ_ERROR_NOT_ENOUGH_SPACE. */
  dest = az_span_create(buf, 2);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            _az_span_url_encode(dest, AZ_SPAN_FROM_STR("  "), &out_len));

  /* Partial encoded bytes are scrubbed when space runs out mid-encode */
  memset(buf, 'Z', 4);
  dest = az_span_create(buf, 3);
  out_len = 77;
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            _az_span_url_encode(dest, AZ_SPAN_FROM_STR(" a"), &out_len));
  ASSERT_EQ(0, out_len);
  ASSERT_EQ(0, buf[0]);
  ASSERT_EQ(0, buf[1]);
  ASSERT_EQ(0, buf[2]);
  ASSERT_EQ('Z', buf[3]);

  /* "a" needs 1 byte, destination is 2 bytes, so it SHOULD WORK. */
  dest = az_span_create(buf, 2);
  ASSERT_EQ(AZ_OK, _az_span_url_encode(dest, AZ_SPAN_FROM_STR("a"), &out_len));

#ifndef __CYGWIN__
  dest = az_span_create(buf, 0);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE,
            _az_span_url_encode(dest, AZ_SPAN_FROM_STR("a"), &out_len));
#endif

  PASS();
}

TEST test_az_span_is_content_equal_all_paths(void) {
  az_span s1 = AZ_SPAN_FROM_STR("a");
  az_span s2 = AZ_SPAN_FROM_STR("a");
  az_span s3 = AZ_SPAN_FROM_STR("b");
  az_span s4 = az_span_empty();

  ASSERT(az_span_is_content_equal(s1, s2));
  ASSERT(!az_span_is_content_equal(s1, s3));
  ASSERT(!az_span_is_content_equal(s1, s4));
  ASSERT(az_span_is_content_equal(s4, s4));
  PASS();
}

TEST test_az_isfinite_false(void) {
  uint64_t inf = (((uint64_t)0x7FF00000) << 32);
  double d_inf;
#if defined(_MSC_VER) && !defined(__clang__)
  memcpy_s(&d_inf, sizeof(d_inf), &inf, sizeof(inf));
#else
  memcpy(&d_inf, &inf, sizeof(d_inf));
#endif
  ASSERT(!_az_isfinite(d_inf));
  PASS();
}

TEST test_az_is_expected_span_fail(void) {
  az_span s = AZ_SPAN_FROM_STR("abc");
  ASSERT_EQ(AZ_ERROR_UNEXPECTED_CHAR,
            _az_is_expected_span(&s, AZ_SPAN_FROM_STR("abd")));

  /* Cover line 246 of c_str_span.h when called via _az_is_expected_span in
   * c_str_span.c */
  {
    az_span s2 = AZ_SPAN_FROM_STR("abc");
    ASSERT_EQ(AZ_OK, _az_is_expected_span(&s2, az_span_empty()));
    ASSERT_EQ(3, az_span_size(s2));
  }

  PASS();
}

TEST test_c_str_span_log_debug(void) {
  ASSERT_EQ(AZ_ERROR_ARG, c_str_span_log_debug(NULL));
  ASSERT_EQ(AZ_OK, c_str_span_log_debug("Test %d\n", 1));
  PASS();
}

TEST test_precondition_default_callback(void) {
  az_precondition_failed_fn cb = az_precondition_failed_get_callback();
  if (cb) {
    cb();
  }
  PASS();
}

TEST test_az_span_overlap_null(void) {
  az_span empty = az_span_empty();
  az_span valid = AZ_SPAN_FROM_STR("valid");
  ASSERT(!_az_span_overlap(empty, valid));
  ASSERT(!_az_span_overlap(valid, empty));
  ASSERT(!_az_span_overlap(empty, empty));
  PASS();
}

TEST test_all_errors(void) {
  uint8_t buffer[100];
  az_span b;
  az_span rem;
  /* u64toa */
  b = az_span_create(buffer, 0);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_u64toa(b, 0, &rem));
  b = az_span_create(buffer, 1);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_u64toa(b, 12, &rem));
  buffer[0] = 'Z';
  buffer[1] = 'Z';
  rem = az_span_empty();
  b = az_span_create(buffer, 2);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_u64toa(b, 123, &rem));
  ASSERT_EQ(2, az_span_size(rem));
  ASSERT_EQ('Z', buffer[0]);
  ASSERT_EQ('Z', buffer[1]);

  /* i64toa */
  b = az_span_create(buffer, 0);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_i64toa(b, -1, &rem));
  b = az_span_create(buffer, 1);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_i64toa(b, -12, &rem));
  buffer[0] = 'Z';
  buffer[1] = 'Z';
  rem = az_span_empty();
  b = az_span_create(buffer, 2);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_i64toa(b, -123, &rem));
  ASSERT_EQ(2, az_span_size(rem));
  ASSERT_EQ('Z', buffer[0]);
  ASSERT_EQ('Z', buffer[1]);

  /* u32toa */
  b = az_span_create(buffer, 0);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_u32toa(b, 0, &rem));
  b = az_span_create(buffer, 1);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_u32toa(b, 12, &rem));
  buffer[0] = 'Z';
  buffer[1] = 'Z';
  rem = az_span_empty();
  b = az_span_create(buffer, 2);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_u32toa(b, 123, &rem));
  ASSERT_EQ(2, az_span_size(rem));
  ASSERT_EQ('Z', buffer[0]);
  ASSERT_EQ('Z', buffer[1]);

  /* i32toa */
  b = az_span_create(buffer, 0);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_i32toa(b, -1, &rem));
  b = az_span_create(buffer, 1);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_i32toa(b, -12, &rem));
  buffer[0] = 'Z';
  buffer[1] = 'Z';
  rem = az_span_empty();
  b = az_span_create(buffer, 2);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_i32toa(b, -123, &rem));
  ASSERT_EQ(2, az_span_size(rem));
  ASSERT_EQ('Z', buffer[0]);
  ASSERT_EQ('Z', buffer[1]);

  /* dtoa */
  b = az_span_create(buffer, 0);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_dtoa(b, -1.2, 2, &rem));
  b = az_span_create(buffer, 1);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_dtoa(b, -1.2, 2, &rem));
  b = az_span_create(buffer, 2);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_dtoa(b, -1.2, 2, &rem));
  b = az_span_create(buffer, 3);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_dtoa(b, -1.2, 2, &rem));
  b = az_span_create(buffer, 4);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_dtoa(b, -1.2, 2, &rem));
  b = az_span_create(buffer, 0);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_dtoa(b, 1.2, 2, &rem));
  b = az_span_create(buffer, 1);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_dtoa(b, 1.2, 2, &rem));
  b = az_span_create(buffer, 2);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_dtoa(b, 1.2, 2, &rem));
  b = az_span_create(buffer, 3);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_dtoa(b, 1.2, 2, &rem));
  b = az_span_create(buffer, 0);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_dtoa(b, 0.0, 2, &rem));
  ASSERT_EQ(0, az_span_size(rem));
  buffer[0] = 'Z';
  b = az_span_create(buffer, 1);
  ASSERT_EQ(AZ_ERROR_NOT_ENOUGH_SPACE, az_span_dtoa(b, 12.0, 2, &rem));
  ASSERT_EQ(0, buffer[0]);
  ASSERT_EQ(1, az_span_size(rem));
  PASS();
}

#if defined(_MSC_VER)
#define memcpy_s mock_memcpy_s
#define memmove_s mock_memmove_s
#define sprintf_s mock_sprintf_s
#define fprintf_s mock_fprintf_s
#define vfprintf_s mock_vfprintf_s
#else
#ifdef memcpy
#undef memcpy
#endif
#define memcpy mock_memcpy
#ifdef memmove
#undef memmove
#endif
#define memmove mock_memmove
#ifdef sprintf
#undef sprintf
#endif
#define sprintf mock_sprintf
#ifdef fprintf
#undef fprintf
#endif
#define fprintf mock_fprintf
#ifdef vfprintf
#undef vfprintf
#endif
#define vfprintf mock_vfprintf
#endif

#ifdef fputc
#undef fputc
#endif
#define fputc mock_fputc
#ifdef fputs
#undef fputs
#endif
#define fputs mock_fputs
#ifdef modf
#undef modf
#endif
#define modf mock_modf

static void mock_reset_cb(void *data) {
  *(int *)data = 0;
#if defined(_MSC_VER)
  g_mock_memcpy_s_fail = 0;
  g_mock_memmove_s_fail = 0;
  g_mock_sprintf_s_fail = 0;
  g_mock_fprintf_s_fail = 0;
  g_mock_vfprintf_s_fail = 0;
#else
  g_mock_memcpy_fail = 0;
  g_mock_memmove_fail = 0;
  g_mock_sprintf_fail = 0;
  g_mock_fprintf_fail = 0;
  g_mock_vfprintf_fail = 0;
#endif
  g_mock_fputc_fail = 0;
  g_mock_fputc_fail_call = 0;
  g_mock_fputc_call_count = 0;
  g_mock_fputs_fail = 0;
  g_mock_modf_fail = 0;
  g_mock_modf_call_count = 0;
}

#include "../c_str_span.c"
#include "../c_str_span_precondition.c"
#include "../c_str_span_printf.c"

#undef memcpy_s
#undef memmove_s
#undef sprintf_s
#undef fprintf_s
#undef vfprintf_s
#undef memcpy
#undef memmove
#undef sprintf
#undef fprintf
#undef vfprintf
#undef fputc
#undef fputs
#undef modf

TEST test_mock_failures(void) {
  az_span b;
  az_span rem;
  uint8_t buffer[100];

  /* 1. modf failure */
  g_mock_modf_fail = 1;
  buffer[0] = 'Z';
  rem = az_span_empty();
  b = az_span_create(buffer, 100);
  ASSERT_EQ(AZ_ERROR_ARG, az_span_dtoa(b, 1.23, 2, &rem));
  ASSERT_EQ(100, az_span_size(rem));
  ASSERT_EQ(0, buffer[0]);
  g_mock_modf_fail = 0;
  g_mock_modf_call_count = 0;

  /* 2. sprintf failure */
#if defined(_MSC_VER)
  g_mock_sprintf_s_fail = 1;
#else
  g_mock_sprintf_fail = 1;
#endif
  b = az_span_create(buffer, 100);
  rem = az_span_empty();
  ASSERT_EQ(AZ_ERROR_ARG, az_span_i64toa(b, 123, &rem));
  ASSERT_EQ(100, az_span_size(rem));
  rem = az_span_empty();
  ASSERT_EQ(AZ_ERROR_ARG, az_span_u64toa(b, 123, &rem));
  ASSERT_EQ(100, az_span_size(rem));
  rem = az_span_empty();
  ASSERT_EQ(AZ_ERROR_ARG, az_span_i32toa(b, 123, &rem));
  ASSERT_EQ(100, az_span_size(rem));
  rem = az_span_empty();
  ASSERT_EQ(AZ_ERROR_ARG, az_span_u32toa(b, 123, &rem));
  ASSERT_EQ(100, az_span_size(rem));
#if defined(_MSC_VER)
  g_mock_sprintf_s_fail = 0;
#else
  g_mock_sprintf_fail = 0;
#endif

  /* 3. memcpy failure */
#if defined(_MSC_VER)
  ASSERT_EQ(0, mock_memcpy_s(buffer, sizeof(buffer), "a", 1));
  ASSERT_EQ(0, mock_memmove_s(buffer, sizeof(buffer), "a", 1));
  g_mock_memcpy_s_fail = 1;
#else
  ASSERT(mock_memcpy(buffer, "a", 1) != NULL);
  ASSERT(mock_memmove(buffer, "a", 1) != NULL);
  g_mock_memcpy_fail = 1;
#endif
  b = az_span_create(buffer, 100);
  {
    double out_val = 99.0;
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atod(AZ_SPAN_FROM_STR("1.23"), &out_val));
    ASSERT(out_val == 99.0);
  }
#if defined(_MSC_VER)
  g_mock_memcpy_s_fail = 0;
#else
  g_mock_memcpy_fail = 0;
#endif

  /* 4. memmove failure */
#if defined(_MSC_VER)
  g_mock_memmove_s_fail = 1;
#else
  g_mock_memmove_fail = 1;
#endif
  b = az_span_create(buffer, 100);
  rem = az_span_empty();
  ASSERT_EQ(AZ_ERROR_ARG, az_span_copy(b, AZ_SPAN_FROM_STR("123"), &rem));
  ASSERT_EQ(100, az_span_size(rem));
  rem = az_span_empty();
  ASSERT_EQ(AZ_ERROR_ARG, az_span_u64toa(b, 123, &rem));
  ASSERT_EQ(100, az_span_size(rem));
  rem = az_span_empty();
  ASSERT_EQ(AZ_ERROR_ARG, az_span_i64toa(b, 123, &rem));
  ASSERT_EQ(100, az_span_size(rem));
  rem = az_span_empty();
  ASSERT_EQ(AZ_ERROR_ARG, az_span_u32toa(b, 123, &rem));
  ASSERT_EQ(100, az_span_size(rem));
  rem = az_span_empty();
  ASSERT_EQ(AZ_ERROR_ARG, az_span_i32toa(b, 123, &rem));
  ASSERT_EQ(100, az_span_size(rem));
  {
    char cbuf[16];
    cbuf[0] = 'Z';
    ASSERT_EQ(AZ_ERROR_ARG,
              az_span_to_str(cbuf, sizeof(cbuf), AZ_SPAN_FROM_STR("123")));
    ASSERT_EQ('\0', cbuf[0]);
  }
#if defined(_MSC_VER)
  g_mock_memmove_s_fail = 0;
#else
  g_mock_memmove_fail = 0;
#endif

  /* 5. fprintf failure */
#if defined(_MSC_VER)
  g_mock_fprintf_s_fail = 1;
#else
  g_mock_fprintf_fail = 1;
#endif
  {
    uint64_t val64 = 0;
    uint32_t val32 = 0;
    int64_t vali64 = 0;
    int32_t vali32 = 0;
    double vald = 0;
    uint8_t d_buf[64];
    az_span d_dest;
    az_span d_out;
    az_span ref_span;
    ptrdiff_t url_out_len = 0;
    uint64_t const inf_bits = (((uint64_t)0x7FF00000) << 32);
    double d_inf;
#if defined(_MSC_VER) && !defined(__clang__)
    (memcpy_s)(&d_inf, sizeof(d_inf), &inf_bits, sizeof(inf_bits));
#else
    (memcpy)(&d_inf, &inf_bits, sizeof(d_inf));
#endif

    /* az_span_atou64 error paths */
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atou64(az_span_empty(), &val64));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atou64(AZ_SPAN_FROM_STR("+"), &val64));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atou64(AZ_SPAN_FROM_STR("1a"), &val64));
    ASSERT_EQ(AZ_ERROR_ARG,
              az_span_atou64(AZ_SPAN_FROM_STR("18446744073709551616"), &val64));

    /* az_span_atou32 error paths */
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atou32(az_span_empty(), &val32));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atou32(AZ_SPAN_FROM_STR("+"), &val32));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atou32(AZ_SPAN_FROM_STR("1a"), &val32));
    ASSERT_EQ(AZ_ERROR_ARG,
              az_span_atou32(AZ_SPAN_FROM_STR("4294967296"), &val32));

    /* az_span_atoi64 error paths */
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atoi64(az_span_empty(), &vali64));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atoi64(AZ_SPAN_FROM_STR("a"), &vali64));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atoi64(AZ_SPAN_FROM_STR("+"), &vali64));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atoi64(AZ_SPAN_FROM_STR("1a"), &vali64));
    ASSERT_EQ(AZ_ERROR_ARG,
              az_span_atoi64(AZ_SPAN_FROM_STR("9223372036854775808"), &vali64));

    /* az_span_atoi32 error paths */
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atoi32(az_span_empty(), &vali32));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atoi32(AZ_SPAN_FROM_STR("a"), &vali32));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atoi32(AZ_SPAN_FROM_STR("+"), &vali32));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atoi32(AZ_SPAN_FROM_STR("1a"), &vali32));
    ASSERT_EQ(AZ_ERROR_ARG,
              az_span_atoi32(AZ_SPAN_FROM_STR("2147483648"), &vali32));

    /* az_span_atod error paths */
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atod(az_span_empty(), &vald));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_atod(AZ_SPAN_FROM_STR("a"), &vald));

    /* az_span_{u64,i64,u32,i32}toa error paths */
    ASSERT_EQ(AZ_ERROR_ARG, az_span_u64toa(az_span_empty(), 1, &d_out));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_i64toa(az_span_empty(), -1, &d_out));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_u32toa(az_span_empty(), 1, &d_out));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_i32toa(az_span_empty(), -1, &d_out));

    /* az_span_to_str error logging path */
    {
      char cbuf[16];
      cbuf[0] = 'Z';
#if defined(_MSC_VER)
      g_mock_memmove_s_fail = 1;
#else
      g_mock_memmove_fail = 1;
#endif
      ASSERT_EQ(AZ_ERROR_ARG,
                az_span_to_str(cbuf, sizeof(cbuf), AZ_SPAN_FROM_STR("123")));
      ASSERT_EQ('\0', cbuf[0]);
#if defined(_MSC_VER)
      g_mock_memmove_s_fail = 0;
#else
      g_mock_memmove_fail = 0;
#endif
    }

    /* az_span_dtoa error paths */
    d_dest = az_span_create(d_buf, sizeof(d_buf));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_dtoa(d_dest, d_inf, 2, &d_out));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_dtoa(az_span_empty(), -1.23, 2, &d_out));
    ASSERT_EQ(AZ_ERROR_ARG, az_span_dtoa(d_dest, 1e18, 2, &d_out));
    ASSERT_EQ(AZ_ERROR_ARG,
              az_span_dtoa(az_span_create(d_buf, 1), 100.0, 2, &d_out));

    /* _az_is_expected_span error paths */
    ref_span = AZ_SPAN_FROM_STR("a");
    ASSERT_EQ(AZ_ERROR_ARG,
              _az_is_expected_span(&ref_span, AZ_SPAN_FROM_STR("ab")));
    ref_span = AZ_SPAN_FROM_STR("ax");
    ASSERT_EQ(AZ_ERROR_ARG,
              _az_is_expected_span(&ref_span, AZ_SPAN_FROM_STR("ab")));

    /* _az_span_url_encode error paths */
    ASSERT_EQ(AZ_ERROR_ARG,
              _az_span_url_encode(az_span_create(d_buf, 0),
                                  AZ_SPAN_FROM_STR("a"), &url_out_len));
    ASSERT_EQ(AZ_ERROR_ARG,
              _az_span_url_encode(az_span_create(d_buf, 1),
                                  AZ_SPAN_FROM_STR(" "), &url_out_len));
  }
  ASSERT_EQ(AZ_ERROR_ARG, c_str_span_log_debug("Hello"));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%d", 123));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%i", 123));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%o", 123));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%u", 123u));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%x", 123u));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%X", 123u));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%e", 1.23));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%E", 1.23));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%f", 1.23));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%F", 1.23));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%g", 1.23));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%G", 1.23));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%a", 1.23));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%A", 1.23));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%p", (void *)NULL));
#if !defined(_MSC_VER)
  {
    int n_val = 0;
    ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%n", &n_val));
  }
#endif
  ASSERT_EQ(AZ_ERROR_ARG,
            az_span_printf((const uint8_t *)"%Q", AZ_SPAN_FROM_STR("\"")));

  /* Test precondition default callback when logging fails */
  {
    az_precondition_failed_fn cb = az_precondition_failed_get_callback();
    if (cb != NULL) {
      cb();
    }
  }
#if defined(_MSC_VER)
  g_mock_fprintf_s_fail = 0;
#else
  g_mock_fprintf_fail = 0;
#endif

  /* 6. vfprintf failure */
#if defined(_MSC_VER)
  g_mock_vfprintf_s_fail = 1;
#else
  g_mock_vfprintf_fail = 1;
#endif
  ASSERT_EQ(AZ_ERROR_ARG, c_str_span_log_debug("Hello %d", 123));
#if defined(_MSC_VER)
  g_mock_vfprintf_s_fail = 0;
#else
  g_mock_vfprintf_fail = 0;
#endif

  /* 7. fputc failure */
  g_mock_fputc_fail = 1;
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%c", 'c'));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"abc"));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%%"));
  ASSERT_EQ(AZ_ERROR_ARG,
            az_span_printf((const uint8_t *)"%Q", AZ_SPAN_FROM_STR("abc")));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%y"));
  g_mock_fputc_fail = 0;

  g_mock_fputc_call_count = 0;
  g_mock_fputc_fail_call = 2;
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%y"));
  g_mock_fputc_fail_call = 0;
  g_mock_fputc_call_count = 0;

  /* 8. fputs failure */
  g_mock_fputs_fail = 1;
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%s", "abc"));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%S", "abc"));
  ASSERT_EQ(AZ_ERROR_ARG, az_span_printf((const uint8_t *)"%Z", "abc"));
  g_mock_fputs_fail = 0;

  PASS();
}

static int g_mock_oom_fail = 0;
static int g_mock_oom_fail_after = 0;
static int g_mock_oom_calls = 0;

struct mock_oom_pool {
  uint8_t storage[32];
  size_t offset;
};

static int mock_allocator_oom(az_span_allocator_context *allocator_context,
                              az_span *out_next_destination) {
  struct mock_oom_pool *pool;
  size_t req;
  size_t avail;

  if (allocator_context == NULL || out_next_destination == NULL) {
    return (int)AZ_ERROR_ARG;
  }

  g_mock_oom_calls++;
  if (g_mock_oom_fail ||
      (g_mock_oom_fail_after > 0 && g_mock_oom_calls > g_mock_oom_fail_after)) {
    *out_next_destination = az_span_empty();
    return (int)AZ_ERROR_OUT_OF_MEMORY;
  }

  pool = (struct mock_oom_pool *)allocator_context->user_context;
  if (pool == NULL) {
    *out_next_destination = az_span_empty();
    return (int)AZ_ERROR_OUT_OF_MEMORY;
  }

  pool->offset += (size_t)allocator_context->bytes_used;
  req = allocator_context->minimum_required_size;
  if (req == 0) {
    req = 1;
  }

  if (pool->offset > sizeof(pool->storage)) {
    *out_next_destination = az_span_empty();
    return (int)AZ_ERROR_OUT_OF_MEMORY;
  }
  avail = sizeof(pool->storage) - pool->offset;
  if (req > avail) {
    *out_next_destination = az_span_empty();
    return (int)AZ_ERROR_OUT_OF_MEMORY;
  }

  *out_next_destination = az_span_create(pool->storage + pool->offset, avail);
  return (int)AZ_OK;
}

TEST test_az_span_allocator_oom(void) {
  az_span_allocator_fn alloc_fn = mock_allocator_oom;
  struct mock_oom_pool pool;
  az_span_allocator_context ctx;
  az_span dest;
  az_span rem;
  int rc;

  memset(&pool, 0, sizeof(pool));
  g_mock_oom_fail = 0;
  g_mock_oom_fail_after = 0;
  g_mock_oom_calls = 0;

  /* Argument validation on allocator callback */
  dest = az_span_empty();
  rc = alloc_fn(NULL, &dest);
  ASSERT_EQ((int)AZ_ERROR_ARG, rc);
  ASSERT(az_result_failed(rc));

  ctx.user_context = &pool;
  ctx.bytes_used = 0;
  ctx.minimum_required_size = 0;
  rc = alloc_fn(&ctx, NULL);
  ASSERT_EQ((int)AZ_ERROR_ARG, rc);

  /* Immediate OOM fault injection */
  g_mock_oom_fail = 1;
  rc = alloc_fn(&ctx, &dest);
  ASSERT_EQ((int)AZ_ERROR_OUT_OF_MEMORY, rc);
  ASSERT(az_result_failed(rc));
  ASSERT_EQ(0, az_span_size(dest));
  g_mock_oom_fail = 0;

  /* Null backing pool triggers OOM */
  ctx.user_context = NULL;
  rc = alloc_fn(&ctx, &dest);
  ASSERT_EQ((int)AZ_ERROR_OUT_OF_MEMORY, rc);
  ASSERT_EQ(0, az_span_size(dest));

  /* Successful multi-chunk non-contiguous allocation followed by N-th call OOM
   */
  ctx.user_context = &pool;
  g_mock_oom_calls = 0;
  g_mock_oom_fail_after = 2;

  ctx.bytes_used = 0;
  ctx.minimum_required_size = 0;
  rc = alloc_fn(&ctx, &dest);
  ASSERT_EQ((int)AZ_OK, rc);
  ASSERT(az_result_succeeded(rc));
  ASSERT_EQ(sizeof(pool.storage), az_span_size(dest));
  ASSERT_EQ(AZ_OK, az_span_copy(dest, AZ_SPAN_FROM_STR("hello"), &rem));

  ctx.bytes_used = 5;
  ctx.minimum_required_size = 6;
  rc = alloc_fn(&ctx, &dest);
  ASSERT_EQ((int)AZ_OK, rc);
  ASSERT_EQ(sizeof(pool.storage) - 5, az_span_size(dest));
  ASSERT_EQ(AZ_OK, az_span_copy(dest, AZ_SPAN_FROM_STR("-world"), &rem));
  ASSERT_MEM_EQ("hello-world", pool.storage, 11);

  /* 3rd call hits g_mock_oom_fail_after == 2 */
  ctx.bytes_used = 6;
  ctx.minimum_required_size = 4;
  rc = alloc_fn(&ctx, &dest);
  ASSERT_EQ((int)AZ_ERROR_OUT_OF_MEMORY, rc);
  ASSERT_EQ(0, az_span_size(dest));

  /* Pool capacity exhaustion OOM */
  g_mock_oom_fail_after = 0;
  ctx.bytes_used = 6;
  ctx.minimum_required_size = 1024;
  rc = alloc_fn(&ctx, &dest);
  ASSERT_EQ((int)AZ_ERROR_OUT_OF_MEMORY, rc);
  ASSERT_EQ(0, az_span_size(dest));

  /* Corrupted bytes_used exceeding pool size triggers OOM safely */
  ctx.bytes_used = 64;
  ctx.minimum_required_size = 1;
  rc = alloc_fn(&ctx, &dest);
  ASSERT_EQ((int)AZ_ERROR_OUT_OF_MEMORY, rc);
  ASSERT_EQ(0, az_span_size(dest));

  g_mock_oom_calls = 0;
  PASS();
}

SUITE(coverage_suite) {
  SET_SETUP(mock_reset_cb, &g_mock_fputc_fail);
  SET_TEARDOWN(mock_reset_cb, &g_mock_fputc_fail);
  printf("1\n");
  RUN_TEST(test_all_errors);
  RUN_TEST(test_c_str_span_log_debug);
  printf("2\n");
  RUN_TEST(test_precondition_default_callback);
  RUN_TEST(test_az_span_overlap_null);
  RUN_TEST(test_az_span_create_from_str_null);
  printf("3\n");
  RUN_TEST(test_az_span_create_null_size_non_zero);
  printf("4\n");
  RUN_TEST(test_az_span_atox_empty);
  printf("5\n");
  RUN_TEST(test_az_span_copy_small_destination);
  printf("6\n");
  RUN_TEST(test_az_span_to_str_small_buffer);
  printf("7\n");
  RUN_TEST(test_az_span_dtoa_special_cases);
  printf("8\n");
  RUN_TEST(test_az_span_copy_u8_empty);
  printf("9\n");
  RUN_TEST(test_az_span_url_encode_all_chars);
  printf("10\n");
  RUN_TEST(test_az_span_is_content_equal_all_paths);
  printf("11\n");
  RUN_TEST(test_az_isfinite_false);
  printf("12\n");
  RUN_TEST(test_az_is_expected_span_fail);
  printf("13\n");
  RUN_TEST(test_az_span_printf_all_specifiers);
  RUN_TEST(test_mock_failures);
  RUN_TEST(test_az_span_allocator_oom);
}
