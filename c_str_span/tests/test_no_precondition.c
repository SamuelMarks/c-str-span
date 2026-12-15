/* clang-format off */
#ifndef AZ_NO_PRECONDITION_CHECKING
#define AZ_NO_PRECONDITION_CHECKING
#endif
#include "c_str_span.h"
#include <greatest.h>
/* clang-format on */

SUITE_EXTERN(no_precondition_suite);

TEST test_az_span_create_inline_no_precondition(void) {
  uint8_t buf[8];
  az_span valid = az_span_create(buf, sizeof(buf));
  az_span unchecked = az_span_create(NULL, 10);

  ASSERT_EQ(sizeof(buf), az_span_size(valid));
  ASSERT_EQ(buf, az_span_ptr(valid));
  ASSERT_EQ(10, az_span_size(unchecked));
  ASSERT_EQ((uint8_t *)NULL, az_span_ptr(unchecked));
  PASS();
}

SUITE(no_precondition_suite) {
  RUN_TEST(test_az_span_create_inline_no_precondition);
}
