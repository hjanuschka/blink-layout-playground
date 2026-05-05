// tests/check.h - tiny assertion helper, no GTest dependency.
#pragma once

#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <string>

namespace blinkie_test {

inline int& fail_count() {
  static int n = 0;
  return n;
}
inline int& pass_count() {
  static int n = 0;
  return n;
}

#define BLINKIE_EXPECT(cond)                                                       \
  do {                                                                         \
    if (cond) {                                                                \
      ::blinkie_test::pass_count()++;                                              \
    } else {                                                                   \
      ::blinkie_test::fail_count()++;                                              \
      std::fprintf(stderr, "FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);     \
    }                                                                          \
  } while (0)

#define BLINKIE_EXPECT_EQ(a, b)                                                    \
  do {                                                                         \
    auto __a = (a);                                                            \
    auto __b = (b);                                                            \
    if (__a == __b) {                                                          \
      ::blinkie_test::pass_count()++;                                              \
    } else {                                                                   \
      ::blinkie_test::fail_count()++;                                              \
      std::ostringstream __os;                                                 \
      __os << __a << " vs " << __b;                                            \
      std::fprintf(stderr, "FAIL %s:%d  %s == %s    (%s)\n", __FILE__,         \
                   __LINE__, #a, #b, __os.str().c_str());                      \
    }                                                                          \
  } while (0)

inline int report() {
  std::fprintf(stderr, "%d passed, %d failed\n", pass_count(), fail_count());
  return fail_count() == 0 ? 0 : 1;
}

}  // namespace blinkie_test
