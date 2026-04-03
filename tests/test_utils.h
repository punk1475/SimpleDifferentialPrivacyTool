#pragma once

#include <cmath>
#include <iostream>

#define EXPECT_TRUE(condition)                                                     \
  do {                                                                             \
    if (!(condition)) {                                                            \
      std::cerr << "EXPECT_TRUE failed at " << __FILE__ << ":" << __LINE__      \
                << " -> " #condition << "\n";                                    \
      return 1;                                                                    \
    }                                                                              \
  } while (false)

#define EXPECT_EQ(actual, expected)                                                \
  do {                                                                             \
    if (!((actual) == (expected))) {                                               \
      std::cerr << "EXPECT_EQ failed at " << __FILE__ << ":" << __LINE__        \
                << " -> actual=" << (actual) << ", expected=" << (expected)      \
                << "\n";                                                          \
      return 1;                                                                    \
    }                                                                              \
  } while (false)

#define EXPECT_NEAR(actual, expected, tolerance)                                   \
  do {                                                                             \
    if (std::fabs((actual) - (expected)) > (tolerance)) {                         \
      std::cerr << "EXPECT_NEAR failed at " << __FILE__ << ":" << __LINE__      \
                << " -> actual=" << (actual) << ", expected=" << (expected)      \
                << ", tol=" << (tolerance) << "\n";                              \
      return 1;                                                                    \
    }                                                                              \
  } while (false)
