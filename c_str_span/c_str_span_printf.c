/**
 * @file
 *
 * @brief Implementation of az_span_printf for formatted output.
 */

/* clang-format off */
#include "c_str_span_log.h"
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>

#include "c_str_span.h"
#include "c_str_span_printf.h"
#include <string.h>
/* clang-format on */

#if defined(_MSC_VER)
/**
 * @brief Internal helper macro for the `%%n` format specifier on MSVC.
 *
 * @param[in] OUT Output stream.
 * @param[in,out] ap Active variadic argument list.
 * @param[out] rc Result code variable updated on error.
 */
#define FPRINTF_N(OUT, ap, rc)                                                 \
  do {                                                                         \
    int *ptr = va_arg(ap, int *);                                              \
    (rc) = AZ_OK;                                                              \
    if (ptr != NULL)                                                           \
      *ptr = 0;                                                                \
  } while ((void)0, 0)
/** @brief Internal doc. */
#define FPRINTF fprintf_s
#else
/**
 * @brief Internal helper macro for the `%%n` format specifier.
 *
 * @param[in] OUT Output stream.
 * @param[in,out] ap Active variadic argument list.
 * @param[out] rc Result code variable updated on error.
 */
#define FPRINTF_N(OUT, ap, rc)                                                 \
  do {                                                                         \
    if (fprintf(OUT, "%n", va_arg(ap, int *)) < 0) {                           \
      (rc) = AZ_ERROR_ARG;                                                     \
      goto cleanup;                                                            \
    }                                                                          \
  } while ((void)0, 0)
/** @brief Internal doc. */
#define FPRINTF fprintf
#endif

/** @brief Internal doc. */
#define AZ_SPAN_FPRINTF(func_name, OUT)                                        \
  enum az_result_core func_name(const uint8_t *format, ...) {                  \
    enum az_result_core rc = AZ_OK;                                            \
    va_list ap;                                                                \
    if (format == NULL) {                                                      \
      return AZ_ERROR_ARG;                                                     \
    }                                                                          \
    va_start(ap, format);                                                      \
                                                                               \
    while (*format) {                                                          \
      if (*format == '%') {                                                    \
        format++;                                                              \
        if (!*format)                                                          \
          break;                                                               \
        switch (*format++) {                                                   \
        case 'c':                                                              \
          if (fputc((char)va_arg(ap, int), OUT) < 0) {                         \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case 'd':                                                              \
        case 'i':                                                              \
          if (FPRINTF(OUT, "%d", va_arg(ap, int)) < 0) {                       \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case 'o':                                                              \
          if (FPRINTF(OUT, "%o", va_arg(ap, unsigned)) < 0) {                  \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case 'u':                                                              \
          if (FPRINTF(OUT, "%u", va_arg(ap, unsigned)) < 0) {                  \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case 'x':                                                              \
          if (FPRINTF(OUT, "%x", va_arg(ap, unsigned)) < 0) {                  \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case 'X':                                                              \
          if (FPRINTF(OUT, "%X", va_arg(ap, unsigned)) < 0) {                  \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case 'e':                                                              \
          if (FPRINTF(OUT, "%e", va_arg(ap, double)) < 0) {                    \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case 'E':                                                              \
          if (FPRINTF(OUT, "%E", va_arg(ap, double)) < 0) {                    \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case 'f':                                                              \
          if (FPRINTF(OUT, "%f", va_arg(ap, double)) < 0) {                    \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case 'F':                                                              \
          if (FPRINTF(OUT, "%f", va_arg(ap, double)) < 0) {                    \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case 'g':                                                              \
          if (FPRINTF(OUT, "%g", va_arg(ap, double)) < 0) {                    \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case 'G':                                                              \
          if (FPRINTF(OUT, "%G", va_arg(ap, double)) < 0) {                    \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case 'a':                                                              \
          if (FPRINTF(OUT, "%f", va_arg(ap, double)) < 0) {                    \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case 'A':                                                              \
          if (FPRINTF(OUT, "%f", va_arg(ap, double)) < 0) {                    \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case 'n':                                                              \
          FPRINTF_N(OUT, ap, rc);                                              \
          break;                                                               \
        case 'p':                                                              \
          if (FPRINTF(OUT, "%p", va_arg(ap, void *)) < 0) {                    \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case 's':                                                              \
        case 'S':                                                              \
        case 'Z':                                                              \
          if (fputs(va_arg(ap, char *), OUT) < 0) {                            \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case '%':                                                              \
          if (fputc('%', OUT) < 0) {                                           \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        case 'Q': {                                                            \
          size_t i;                                                            \
          const az_span span = va_arg(ap, az_span);                            \
          const uint8_t *const span_ptr = az_span_ptr(span);                   \
          for (i = 0; i < az_span_size(span); i++) {                           \
            if (iscntrl(span_ptr[i]) || span_ptr[i] == '\\' ||                 \
                span_ptr[i] == '\"' || span_ptr[i] == '\'') {                  \
              if (FPRINTF(OUT, "\\%03o", (unsigned int)span_ptr[i]) < 0) {     \
                rc = AZ_ERROR_ARG;                                             \
                goto cleanup;                                                  \
              }                                                                \
            } else {                                                           \
              if (fputc(span_ptr[i], OUT) < 0) {                               \
                rc = AZ_ERROR_ARG;                                             \
                goto cleanup;                                                  \
              }                                                                \
            }                                                                  \
          }                                                                    \
          break;                                                               \
        }                                                                      \
        default:                                                               \
          if (fputc('%', OUT) < 0) {                                           \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          if (fputc(*(format - 1), OUT) < 0) {                                 \
            rc = AZ_ERROR_ARG;                                                 \
            goto cleanup;                                                      \
          }                                                                    \
          break;                                                               \
        }                                                                      \
      } else {                                                                 \
        if (fputc(*format++, OUT) < 0) {                                       \
          rc = AZ_ERROR_ARG;                                                   \
          goto cleanup;                                                        \
        }                                                                      \
      }                                                                        \
    }                                                                          \
  cleanup:                                                                     \
    va_end(ap);                                                                \
    return rc;                                                                 \
  }

AZ_SPAN_FPRINTF(az_span_printf, stdout)
