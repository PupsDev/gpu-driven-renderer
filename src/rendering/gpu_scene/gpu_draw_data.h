#ifndef RENDERER_RENDERING_GPU_SCENE_GPU_DRAW_DATA_H_
#define RENDERER_RENDERING_GPU_SCENE_GPU_DRAW_DATA_H_

#include <cstdint>
#include <type_traits>

namespace renderer {

struct GpuDrawData {
  std::uint32_t instance_id = 0;
  std::uint32_t cluster_id = 0;
};

static_assert(sizeof(GpuDrawData) == 8);
static_assert(std::is_standard_layout_v<GpuDrawData>);
static_assert(std::is_trivially_copyable_v<GpuDrawData>);

}  // namespace renderer

#endif  // RENDERER_RENDERING_GPU_SCENE_GPU_DRAW_DATA_H_