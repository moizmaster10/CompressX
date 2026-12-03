#include <gtest/gtest.h>
#include <cstring>
#include "core/version.hpp"

TEST(SmokeTest, CoreVersionIsNonEmpty) {
    const char* v = compressx::core::version();
    ASSERT_NE(v, nullptr);
    EXPECT_GT(std::strlen(v), 0u);
    EXPECT_STREQ(v, "0.1.0");
}
