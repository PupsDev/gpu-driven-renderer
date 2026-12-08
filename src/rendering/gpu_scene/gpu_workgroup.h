#ifndef RENDERER_RENDERING_GPU_SCENE_GPU_WORKGROUP_H_
#define RENDERER_RENDERING_GPU_SCENE_GPU_WORKGROUP_H_

#include <cstdint>
#include <type_traits>

namespace renderer {

struct GpuWorkgroup {
  std::uint32_t instance_id = 0;
  std::uint32_t first_local_cluster = 0;
};

static_assert(sizeof(GpuWorkgroup) == 8);
static_assert(std::is_standard_layout_v<GpuWorkgroup>);
static_assert(std::is_trivially_copyable_v<GpuWorkgroup>);

}  // namespace renderer

#endif  // RENDERER_RENDERING_GPU_SCENE_GPU_WORKGROUP_H_