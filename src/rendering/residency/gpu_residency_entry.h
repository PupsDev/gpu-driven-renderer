#ifndef RENDERER_RENDERING_RESIDENCY_GPU_RESIDENCY_ENTRY_H_
#define RENDERER_RENDERING_RESIDENCY_GPU_RESIDENCY_ENTRY_H_

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace renderer {

struct alignas(16) GpuResidencyEntry {
  std::uint32_t first_index = 0;
  std::int32_t base_vertex = 0;

  std::uint32_t index_count = 0;
  std::uint32_t resident = 0;
};

static_assert(sizeof(GpuResidencyEntry) == 16);
static_assert(alignof(GpuResidencyEntry) == 16);

static_assert(
    std::is_standard_layout_v<GpuResidencyEntry>);

static_assert(
    std::is_trivially_copyable_v<GpuResidencyEntry>);

static_assert(offsetof(GpuResidencyEntry, first_index) == 0);
static_assert(offsetof(GpuResidencyEntry, base_vertex) == 4);
static_assert(offsetof(GpuResidencyEntry, index_count) == 8);
static_assert(offsetof(GpuResidencyEntry, resident) == 12);

}  // namespace renderer

#endif