#include "graphics/allocators/free_list_allocator.h"

#include <algorithm>
#include <iterator>
#include <stdexcept>

namespace renderer {

FreeListAllocator::FreeListAllocator(std::size_t capacity)
    : capacity_(capacity) {
  Reset();
}

std::optional<Allocation> FreeListAllocator::Allocate(std::size_t size,
                                                      std::size_t alignment) {
  if (alignment == 0) {
    throw std::invalid_argument(
        "Allocation alignment must be greater than zero");
  }

  if (size == 0 || size > free_size()) {
    return std::nullopt;
  }

  // First-fit search.
  for (auto it = free_blocks_.begin(); it != free_blocks_.end(); ++it) {
    const std::size_t block_offset = it->first;
    const std::size_t block_size = it->second;

    // Compute alignment padding without assuming
    // power-of-two alignment.
    const std::size_t remainder = block_offset % alignment;

    const std::size_t padding = remainder == 0 ? 0 : alignment - remainder;

    // Avoid overflow and check available space.
    if (padding > block_size || size > block_size - padding) {
      continue;
    }

    const std::size_t aligned_offset = block_offset + padding;

    const std::size_t remaining_size = block_size - padding - size;

    const Allocation allocation{.offset = aligned_offset, .size = size};

    // Remove the original free range.
    free_blocks_.erase(it);

    // Preserve unused alignment padding.
    if (padding > 0) {
      free_blocks_.emplace(block_offset, padding);
    }

    // Preserve the remaining free range.
    if (remaining_size > 0) {
      free_blocks_.emplace(allocation.End(), remaining_size);
    }

    active_allocations_.emplace(allocation.offset, allocation.size);

    used_size_ += allocation.size;

    return allocation;
  }

  // Insufficient contiguous aligned memory.
  return std::nullopt;
}

void FreeListAllocator::Free(const Allocation& allocation) {
  const auto it = active_allocations_.find(allocation.offset);

  if (it == active_allocations_.end() || it->second != allocation.size) {
    throw std::invalid_argument("Invalid allocation or double free");
  }

  InsertFreeBlock(allocation.offset, allocation.size);

  active_allocations_.erase(it);

  used_size_ -= allocation.size;
}

void FreeListAllocator::InsertFreeBlock(std::size_t offset, std::size_t size) {
  auto next = free_blocks_.lower_bound(offset);

  // Merge with the preceding free block.
  if (next != free_blocks_.begin()) {
    const auto previous = std::prev(next);

    const std::size_t previous_end = previous->first + previous->second;

    if (previous_end == offset) {
      offset = previous->first;
      size += previous->second;

      free_blocks_.erase(previous);
    }
  }

  // Merge with the following free block.
  if (next != free_blocks_.end() && offset + size == next->first) {
    size += next->second;

    free_blocks_.erase(next);
  }

  free_blocks_.emplace(offset, size);
}

void FreeListAllocator::Reset() {
  free_blocks_.clear();
  active_allocations_.clear();

  used_size_ = 0;

  if (capacity_ > 0) {
    free_blocks_.emplace(0, capacity_);
  }
}

bool FreeListAllocator::Owns(const Allocation& allocation) const {
  const auto it = active_allocations_.find(allocation.offset);

  return it != active_allocations_.end() && it->second == allocation.size;
}

std::size_t FreeListAllocator::GetLargestFreeBlock() const {
  std::size_t largest = 0;

  for (const auto& [offset, size] : free_blocks_) {
    largest = std::max(largest, size);
  }

  return largest;
}

double FreeListAllocator::GetUtilization() const {
  if (capacity_ == 0) {
    return 0.0;
  }

  return static_cast<double>(used_size_) / static_cast<double>(capacity_);
}

double FreeListAllocator::GetFragmentation() const {
  const std::size_t available = free_size();

  if (available == 0) {
    return 0.0;
  }

  return 1.0 - static_cast<double>(GetLargestFreeBlock()) /
                   static_cast<double>(available);
}

}  // namespace renderer