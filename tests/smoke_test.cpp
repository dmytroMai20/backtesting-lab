#include "bt/version.hpp"

#include <gtest/gtest.h>

#include <string_view>

TEST(ToolchainSmoke, VersionIsNonEmpty) {
  const char* v = bt::version();
  ASSERT_NE(v, nullptr);
  EXPECT_FALSE(std::string_view{v}.empty());
}
