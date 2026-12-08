#include "graphics/allocators/allocation.h"

#include <gtest/gtest.h>

namespace renderer {
namespace {

TEST(AllocationTest, DefaultAllocationIsInvalid) {
  const Allocation allocation;

  EXPECT_EQ(allocation.offset, 0u);
  EXPECT_EQ(allocation.size, 0u);
  EXPECT_FALSE(allocation.IsValid());
}

TEST(AllocationTest, NonEmptyAllocationIsValid) {
  const Allocation allocation{
    .offset = 256,
    .size = 128
};

  EXPECT_TRUE(allocation.IsValid());
}

TEST(AllocationTest, ZeroOffsetIsValid) {
  const Allocation allocation{
    .offset = 0,
    .size = 128
};

  EXPECT_TRUE(allocation.IsValid());
}

TEST(AllocationTest, ZeroSizeIsInvalid) {
  const Allocation allocation{
    .offset = 256,
    .size = 0
};

  EXPECT_FALSE(allocation.IsValid());
}

TEST(AllocationTest, EndReturnsExclusiveOffset) {
  const Allocation allocation{
    .offset = 256,
    .size = 384
};

  EXPECT_EQ(allocation.End(), 640u);
}

TEST(AllocationTest, EqualAllocationsCompareEqual) {
  const Allocation a{128, 256};
  const Allocation b{128, 256};

  EXPECT_EQ(a, b);
}

TEST(AllocationTest, DifferentOffsetsCompareUnequal) {
  const Allocation a{128, 256};
  const Allocation b{512, 256};

  EXPECT_NE(a, b);
}

TEST(AllocationTest, DifferentSizesCompareUnequal) {
  const Allocation a{128, 256};
  const Allocation b{128, 512};

  EXPECT_NE(a, b);
}

}  // namespace
}  // namespace renderer