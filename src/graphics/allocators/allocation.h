#ifndef RENDERER_GRAPHICS_ALLOCATORS_ALLOCATION_H_
#define RENDERER_GRAPHICS_ALLOCATORS_ALLOCATION_H_

#include <cstddef>

namespace renderer {

struct Allocation {
  std::size_t offset = 0;
  std::size_t size = 0;

  [[nodiscard]] bool IsValid() const {
    return size > 0;
  }

  [[nodiscard]] std::size_t End() const {
    return offset + size;
  }

  bool operator==(const Allocation& other) const = default;
};

}  // namespace renderer

#endif  // RENDERER_GRAPHICS_ALLOCATORS_ALLOCATION_H_