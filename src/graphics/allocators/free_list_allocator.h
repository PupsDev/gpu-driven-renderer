#ifndef RENDERER_GRAPHICS_ALLOCATORS_FREE_LIST_ALLOCATOR_H_
#define RENDERER_GRAPHICS_ALLOCATORS_FREE_LIST_ALLOCATOR_H_

#include <cstddef>
#include <map>
#include <optional>

#include "graphics/allocators/allocation.h"

namespace renderer {

class FreeListAllocator {
public:
  explicit FreeListAllocator(std::size_t capacity);

  FreeListAllocator(const FreeListAllocator&) = delete;
  FreeListAllocator& operator=(const FreeListAllocator&) = delete;

  [[nodiscard]] std::optional<Allocation> Allocate(
      std::size_t size,
      std::size_t alignment = 1);

  void Free(const Allocation& allocation);

  void Reset();

  [[nodiscard]] bool Owns(
      const Allocation& allocation) const;

  [[nodiscard]] std::size_t capacity() const {
    return capacity_;
  }

  [[nodiscard]] std::size_t used_size() const {
    return used_size_;
  }

  [[nodiscard]] std::size_t free_size() const {
    return capacity_ - used_size_;
  }

  [[nodiscard]] std::size_t allocation_count() const {
    return active_allocations_.size();
  }

  [[nodiscard]] std::size_t free_block_count() const {
    return free_blocks_.size();
  }

  [[nodiscard]] std::size_t GetLargestFreeBlock() const;

  [[nodiscard]] double GetUtilization() const;

  [[nodiscard]] double GetFragmentation() const;

private:
  void InsertFreeBlock(std::size_t offset,
                       std::size_t size);

  std::size_t capacity_ = 0;
  std::size_t used_size_ = 0;

  // Offset -> size.
  std::map<std::size_t, std::size_t> free_blocks_;

  // Offset -> size of active allocations.
  std::map<std::size_t, std::size_t> active_allocations_;
};

}  // namespace renderer

#endif  // RENDERER_GRAPHICS_ALLOCATORS_FREE_LIST_ALLOCATOR_H_