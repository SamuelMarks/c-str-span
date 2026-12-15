/* clang-format off */
#include "c_str_span_crt_mock.h"
/* clang-format on */

#if defined(_MSC_VER)
int g_mock_memcpy_s_fail = 0;
int g_mock_memmove_s_fail = 0;
int g_mock_sprintf_s_fail = 0;
int g_mock_fprintf_s_fail = 0;
int g_mock_vfprintf_s_fail = 0;

int mock_memcpy_s(void *dest, size_t destsz, const void *src, size_t count) {
  if (g_mock_memcpy_s_fail)
    return -1;
  return (memcpy_s)(dest, destsz, src, count);
}

int mock_memmove_s(void *dest, size_t destsz, const void *src, size_t count) {
  if (g_mock_memmove_s_fail)
    return -1;
  return (memmove_s)(dest, destsz, src, count);
}

int mock_sprintf_s(char *buffer, size_t sizeOfBuffer, const char *format, ...) {
  if (g_mock_sprintf_s_fail)
    return -1;
  {
    va_list args;
    int res;
    va_start(args, format);
    res = vsprintf_s(buffer, sizeOfBuffer, format, args);
    va_end(args);
    return res;
  }
}

int mock_fprintf_s(FILE *stream, const char *format, ...) {
  if (g_mock_fprintf_s_fail)
    return -1;
  {
    va_list args;
    int res;
    va_start(args, format);
    res = vfprintf_s(stream, format, args);
    va_end(args);
    return res;
  }
}

int mock_vfprintf_s(FILE *stream, const char *format, va_list argptr) {
  if (g_mock_vfprintf_s_fail)
    return -1;
  return (vfprintf_s)(stream, format, argptr);
}
#else
int g_mock_memcpy_fail = 0;
int g_mock_memmove_fail = 0;
int g_mock_sprintf_fail = 0;
int g_mock_fprintf_fail = 0;
int g_mock_vfprintf_fail = 0;

void *mock_memcpy(void *dest, const void *src, size_t n) {
  if (g_mock_memcpy_fail)
    return NULL;
  return (memcpy)(dest, src, n);
}

void *mock_memmove(void *dest, const void *src, size_t n) {
  if (g_mock_memmove_fail)
    return NULL;
  return (memmove)(dest, src, n);
}

int mock_sprintf(char *str, const char *format, ...) {
  if (g_mock_sprintf_fail)
    return -1;
  {
    va_list args;
    int res;
    va_start(args, format);
    res = vsprintf(str, format, args);
    va_end(args);
    return res;
  }
}

int mock_fprintf(FILE *stream, const char *format, ...) {
  if (g_mock_fprintf_fail)
    return -1;
  {
    va_list args;
    int res;
    va_start(args, format);
    res = vfprintf(stream, format, args);
    va_end(args);
    return res;
  }
}

int mock_vfprintf(FILE *stream, const char *format, va_list arg) {
  if (g_mock_vfprintf_fail)
    return -1;
  return (vfprintf)(stream, format, arg);
}
#endif

int g_mock_fputc_fail = 0;
int g_mock_fputc_fail_call = 0;
int g_mock_fputc_call_count = 0;
int g_mock_fputs_fail = 0;
int g_mock_modf_fail = 0;
int g_mock_modf_call_count = 0;

int mock_fputc(int character, FILE *stream) {
  g_mock_fputc_call_count++;
  if (g_mock_fputc_fail || (g_mock_fputc_fail_call > 0 &&
                            g_mock_fputc_call_count == g_mock_fputc_fail_call))
    return -1;
  return (fputc)(character, stream);
}

int mock_fputs(const char *str, FILE *stream) {
  if (g_mock_fputs_fail)
    return -1;
  return (fputs)(str, stream);
}

double mock_modf(double x, double *intpart) {
  if (g_mock_modf_fail) {
    if (g_mock_modf_call_count == 1) {
      return -1.0;
    }
    g_mock_modf_call_count++;
  }
  return (modf)(x, intpart);
}
