#ifndef RENDERER_RENDERING_CLUSTERED_GPU_CULLING_STATISTICS_H_
#define RENDERER_RENDERING_CLUSTERED_GPU_CULLING_STATISTICS_H_

#include <cstdint>

namespace renderer {

struct GpuCullingStatistics {
  std::uint32_t visible_clusters = 0;
  std::uint32_t culled_clusters = 0;
  std::uint32_t rendered_triangles = 0;
  std::uint32_t total_clusters = 0;
};

static_assert(sizeof(GpuCullingStatistics) == 16);

}  // namespace renderer

#endif