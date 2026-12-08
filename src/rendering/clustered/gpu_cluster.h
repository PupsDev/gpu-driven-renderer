#ifndef RENDERER_RENDERING_CLUSTERED_GPU_CLUSTER_H_
#define RENDERER_RENDERING_CLUSTERED_GPU_CLUSTER_H_

#include <cstddef>
#include <cstdint>

namespace renderer {

struct alignas(16) GpuCluster {
  // Bounding sphere.
  float center_x = 0.0f;
  float center_y = 0.0f;
  float center_z = 0.0f;
  float radius = -1.0f;

  // Geometry.
  std::uint32_t first_index = 0;
  std::uint32_t index_count = 0;

  // Reserved for future use.
  std::uint32_t padding0 = 0;
  std::uint32_t padding1 = 0;
};

static_assert(sizeof(GpuCluster) == 32);
static_assert(alignof(GpuCluster) == 16);
static_assert(offsetof(GpuCluster, first_index) == 16);

}  // namespace renderer

#endif  // RENDERER_RENDERING_CLUSTERED_GPU_CLUSTER_H_