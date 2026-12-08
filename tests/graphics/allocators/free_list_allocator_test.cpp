#include "graphics/allocators/free_list_allocator.h"

#include <gtest/gtest.h>

#include <stdexcept>

namespace renderer {
namespace {

TEST(FreeListAllocatorTest, InitialState) {
  FreeListAllocator allocator(1024);

  EXPECT_EQ(allocator.capacity(), 1024u);
  EXPECT_EQ(allocator.used_size(), 0u);
  EXPECT_EQ(allocator.free_size(), 1024u);
  EXPECT_EQ(allocator.allocation_count(), 0u);
  EXPECT_EQ(allocator.free_block_count(), 1u);
  EXPECT_EQ(allocator.GetLargestFreeBlock(), 1024u);
}

TEST(FreeListAllocatorTest, AllocateSingleBlock) {
  FreeListAllocator allocator(1024);

  const auto allocation = allocator.Allocate(256);

  ASSERT_TRUE(allocation.has_value());

  EXPECT_EQ(allocation->offset, 0u);
  EXPECT_EQ(allocation->size, 256u);

  EXPECT_EQ(allocator.used_size(), 256u);
  EXPECT_EQ(allocator.free_size(), 768u);
  EXPECT_TRUE(allocator.Owns(*allocation));
}

TEST(FreeListAllocatorTest, AllocateMultipleBlocks) {
  FreeListAllocator allocator(1024);

  const auto a = allocator.Allocate(128);
  const auto b = allocator.Allocate(256);
  const auto c = allocator.Allocate(64);

  ASSERT_TRUE(a.has_value());
  ASSERT_TRUE(b.has_value());
  ASSERT_TRUE(c.has_value());

  EXPECT_EQ(a->offset, 0u);
  EXPECT_EQ(b->offset, 128u);
  EXPECT_EQ(c->offset, 384u);

  EXPECT_EQ(allocator.used_size(), 448u);
}

TEST(FreeListAllocatorTest, AllocateEntireCapacity) {
  FreeListAllocator allocator(1024);

  const auto allocation = allocator.Allocate(1024);

  ASSERT_TRUE(allocation.has_value());

  EXPECT_EQ(allocator.free_size(), 0u);
  EXPECT_EQ(allocator.free_block_count(), 0u);
  EXPECT_FALSE(allocator.Allocate(1).has_value());
}

TEST(FreeListAllocatorTest, InsufficientCapacity) {
  FreeListAllocator allocator(1024);

  EXPECT_FALSE(allocator.Allocate(2048).has_value());
  EXPECT_EQ(allocator.used_size(), 0u);
}

TEST(FreeListAllocatorTest, ZeroSizeAllocation) {
  FreeListAllocator allocator(1024);

  EXPECT_FALSE(allocator.Allocate(0).has_value());
}

TEST(FreeListAllocatorTest, InvalidAlignment) {
  FreeListAllocator allocator(1024);

  EXPECT_THROW(
      allocator.Allocate(128, 0),
      std::invalid_argument);
}

TEST(FreeListAllocatorTest, AlignedAllocation) {
  FreeListAllocator allocator(1024);

  const auto a = allocator.Allocate(100);
  const auto b = allocator.Allocate(128, 64);

  ASSERT_TRUE(a.has_value());
  ASSERT_TRUE(b.has_value());

  EXPECT_EQ(b->offset, 128u);
  EXPECT_EQ(b->offset % 64, 0u);

  EXPECT_EQ(allocator.used_size(), 228u);
  EXPECT_EQ(allocator.free_size(), 796u);
  EXPECT_EQ(allocator.free_block_count(), 2u);
}

TEST(FreeListAllocatorTest, NonPowerOfTwoAlignment) {
  FreeListAllocator allocator(1024);

  const auto a = allocator.Allocate(13);
  const auto b = allocator.Allocate(24, 12);

  ASSERT_TRUE(a.has_value());
  ASSERT_TRUE(b.has_value());

  EXPECT_EQ(b->offset, 24u);
  EXPECT_EQ(b->offset % 12, 0u);
}

TEST(FreeListAllocatorTest, ReuseAlignmentPadding) {
  FreeListAllocator allocator(1024);

  const auto a = allocator.Allocate(100);
  const auto b = allocator.Allocate(128, 64);
  const auto c = allocator.Allocate(20);

  ASSERT_TRUE(a.has_value());
  ASSERT_TRUE(b.has_value());
  ASSERT_TRUE(c.has_value());

  EXPECT_EQ(c->offset, 100u);
}

TEST(FreeListAllocatorTest, FreeAllocation) {
  FreeListAllocator allocator(1024);

  const auto allocation = allocator.Allocate(256);

  ASSERT_TRUE(allocation.has_value());

  allocator.Free(*allocation);

  EXPECT_EQ(allocator.used_size(), 0u);
  EXPECT_EQ(allocator.free_size(), 1024u);
  EXPECT_FALSE(allocator.Owns(*allocation));
}

TEST(FreeListAllocatorTest, ReuseFreedBlock) {
  FreeListAllocator allocator(1024);

  const auto a = allocator.Allocate(128);
  const auto b = allocator.Allocate(256);

  ASSERT_TRUE(a.has_value());
  ASSERT_TRUE(b.has_value());

  allocator.Free(*a);

  const auto c = allocator.Allocate(64);

  ASSERT_TRUE(c.has_value());

  EXPECT_EQ(c->offset, 0u);
}

TEST(FreeListAllocatorTest, CoalesceAdjacentBlocks) {
  FreeListAllocator allocator(1024);

  const auto a = allocator.Allocate(256);
  const auto b = allocator.Allocate(256);
  const auto c = allocator.Allocate(256);

  ASSERT_TRUE(a.has_value());
  ASSERT_TRUE(b.has_value());
  ASSERT_TRUE(c.has_value());

  allocator.Free(*a);
  allocator.Free(*c);

  EXPECT_EQ(allocator.free_block_count(), 2u);

  allocator.Free(*b);

  EXPECT_EQ(allocator.free_block_count(), 1u);
  EXPECT_EQ(allocator.GetLargestFreeBlock(), 1024u);
  EXPECT_EQ(allocator.used_size(), 0u);
}

TEST(FreeListAllocatorTest, RejectDoubleFree) {
  FreeListAllocator allocator(1024);

  const auto allocation = allocator.Allocate(128);

  ASSERT_TRUE(allocation.has_value());

  allocator.Free(*allocation);

  EXPECT_THROW(
      allocator.Free(*allocation),
      std::invalid_argument);
}

TEST(FreeListAllocatorTest, RejectInvalidAllocation) {
  FreeListAllocator allocator(1024);

  EXPECT_THROW(
      allocator.Free(Allocation{128, 256}),
      std::invalid_argument);
}

TEST(FreeListAllocatorTest, RejectIncorrectSize) {
  FreeListAllocator allocator(1024);

  const auto allocation = allocator.Allocate(128);

  ASSERT_TRUE(allocation.has_value());

  EXPECT_THROW(
      allocator.Free(Allocation{allocation->offset, 64}),
      std::invalid_argument);

  EXPECT_TRUE(allocator.Owns(*allocation));
}

TEST(FreeListAllocatorTest, FragmentationPreventsAllocation) {
  FreeListAllocator allocator(1024);

  const auto a = allocator.Allocate(256);
  const auto b = allocator.Allocate(256);
  const auto c = allocator.Allocate(256);
  const auto d = allocator.Allocate(256);

  ASSERT_TRUE(a.has_value());
  ASSERT_TRUE(b.has_value());
  ASSERT_TRUE(c.has_value());
  ASSERT_TRUE(d.has_value());

  allocator.Free(*a);
  allocator.Free(*c);

  EXPECT_EQ(allocator.free_size(), 512u);
  EXPECT_EQ(allocator.GetLargestFreeBlock(), 256u);

  EXPECT_FALSE(allocator.Allocate(384).has_value());

  EXPECT_DOUBLE_EQ(
      allocator.GetFragmentation(), 0.5);
}

TEST(FreeListAllocatorTest, Utilization) {
  FreeListAllocator allocator(1024);

  ASSERT_TRUE(allocator.Allocate(256).has_value());

  EXPECT_DOUBLE_EQ(
      allocator.GetUtilization(), 0.25);
}

TEST(FreeListAllocatorTest, Reset) {
  FreeListAllocator allocator(1024);

  ASSERT_TRUE(allocator.Allocate(256).has_value());
  ASSERT_TRUE(allocator.Allocate(128).has_value());

  allocator.Reset();

  EXPECT_EQ(allocator.used_size(), 0u);
  EXPECT_EQ(allocator.free_size(), 1024u);
  EXPECT_EQ(allocator.allocation_count(), 0u);
  EXPECT_EQ(allocator.free_block_count(), 1u);
}

TEST(FreeListAllocatorTest, ZeroCapacity) {
  FreeListAllocator allocator(0);

  EXPECT_FALSE(allocator.Allocate(1).has_value());

  EXPECT_EQ(allocator.free_block_count(), 0u);
  EXPECT_DOUBLE_EQ(allocator.GetUtilization(), 0.0);
  EXPECT_DOUBLE_EQ(allocator.GetFragmentation(), 0.0);
}

}  // namespace
}  // namespace renderer