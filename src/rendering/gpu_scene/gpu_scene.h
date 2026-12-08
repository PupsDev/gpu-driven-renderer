#ifndef RENDERER_RENDERING_GPU_SCENE_GPU_SCENE_H_
#define RENDERER_RENDERING_GPU_SCENE_GPU_SCENE_H_

#include <cstddef>
#include <cstdint>
#include <vector>

#include "graphics/storage_buffer.h"
#include "rendering/gpu_scene/gpu_instance.h"
#include "rendering/gpu_scene/gpu_workgroup.h"
#include "rendering/gpu_scene/gpu_draw_data.h"

namespace renderer {

class Scene;
class AssetManager;

class GpuScene {
public:
  static constexpr GLuint kWorkgroupSize = 256;

  static constexpr GLuint kInstanceBinding = 3;
  static constexpr GLuint kWorkgroupBinding = 4;
  static constexpr GLuint kDrawDataBinding = 5;

  GpuScene() = default;

  GpuScene(const GpuScene&) = delete;
  GpuScene& operator=(const GpuScene&) = delete;

  // Rebuild and upload the GPU representation of the scene.
  void Update(const Scene& scene,
              const AssetManager& assets);

  void Bind() const;
  void Unbind() const;

  void Clear();

  [[nodiscard]] bool empty() const {
    return command_count_ == 0;
  }

  [[nodiscard]] std::size_t instance_count() const {
    return instances_.size();
  }

  [[nodiscard]] std::size_t workgroup_count() const {
    return workgroups_.size();
  }

  [[nodiscard]] std::size_t command_count() const {
    return command_count_;
  }

  [[nodiscard]] std::size_t GetUsedMemory() const;

  [[nodiscard]] std::size_t GetAllocatedMemory() const;

  [[nodiscard]] const std::vector<GpuInstance>&
  instances() const {
    return instances_;
  }

  [[nodiscard]] const std::vector<GpuWorkgroup>&
  workgroups() const {
    return workgroups_;
  }

private:
  // CPU-side staging data.
  std::vector<GpuInstance> instances_;
  std::vector<GpuWorkgroup> workgroups_;

  // GPU-side scene data.
  StorageBuffer<GpuInstance> instance_buffer_;
  StorageBuffer<GpuWorkgroup> workgroup_buffer_;
  StorageBuffer<GpuDrawData> draw_data_buffer_;

  std::size_t command_count_ = 0;
};

}  // namespace renderer

#endif  // RENDERER_RENDERING_GPU_SCENE_GPU_SCENE_H_