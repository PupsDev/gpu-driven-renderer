#ifndef RENDERER_RENDERING_GPU_SCENE_GPU_INSTANCE_H_
#define RENDERER_RENDERING_GPU_SCENE_GPU_INSTANCE_H_

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <glm/glm.hpp>

namespace renderer {

struct alignas(16) GpuInstance {
  // Object-to-world transformation.
  glm::mat4 model{1.0f};

  // Geometry pool offsets.
  std::uint32_t first_cluster = 0;
  std::uint32_t cluster_count = 0;
  std::uint32_t first_index = 0;
  std::int32_t base_vertex = 0;

  // Indirect command buffer offset.
  std::uint32_t first_command = 0;

  // Maximum absolute scale for bounding sphere culling.
  float max_scale = 1.0f;

  // Padding for std430 alignment.
  std::uint32_t padding0 = 0;
  std::uint32_t padding1 = 0;
};

static_assert(std::is_standard_layout_v<GpuInstance>);
static_assert(std::is_trivially_copyable_v<GpuInstance>);

static_assert(sizeof(GpuInstance) == 96);
static_assert(alignof(GpuInstance) == 16);

static_assert(offsetof(GpuInstance, model) == 0);
static_assert(offsetof(GpuInstance, first_cluster) == 64);
static_assert(offsetof(GpuInstance, cluster_count) == 68);
static_assert(offsetof(GpuInstance, first_index) == 72);
static_assert(offsetof(GpuInstance, base_vertex) == 76);
static_assert(offsetof(GpuInstance, first_command) == 80);
static_assert(offsetof(GpuInstance, max_scale) == 84);

}  // namespace renderer

#endif  // RENDERER_RENDERING_GPU_SCENE_GPU_INSTANCE_H_