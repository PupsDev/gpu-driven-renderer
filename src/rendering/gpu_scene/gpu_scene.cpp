#include "rendering/gpu_scene/gpu_scene.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

#include "assets/asset_manager.h"
#include "assets/mesh_asset.h"
#include "rendering/clustered/gpu_cluster.h"
#include "rendering/geometry/geometry_allocation.h"
#include "rendering/geometry/geometry_pool.h"
#include "scene/scene.h"

namespace renderer {
namespace {

std::uint32_t CheckedUInt32(std::size_t value) {
  if (value > std::numeric_limits<std::uint32_t>::max()) {
    throw std::overflow_error(
        "GPU scene offset exceeds uint32_t");
  }

  return static_cast<std::uint32_t>(value);
}

std::int32_t CheckedInt32(std::size_t value) {
  if (value >
      static_cast<std::size_t>(
          std::numeric_limits<std::int32_t>::max())) {
    throw std::overflow_error(
        "GPU scene offset exceeds int32_t");
  }

  return static_cast<std::int32_t>(value);
}

}  // namespace

// ------------------------------------------------------------
// Scene construction.
// ------------------------------------------------------------

void GpuScene::Update(
    const Scene& scene,
    const AssetManager& assets) {
  Clear();

  if (!assets.HasGeometryPool()) {
    return;
  }

  const GeometryPool& pool =
      assets.GetGeometryPool();

  instances_.reserve(scene.instances().size());

  // Maximum number of workgroups supported by a 1D dispatch.
  GLint max_workgroup_count = 0;

  glGetIntegeri_v(
      GL_MAX_COMPUTE_WORK_GROUP_COUNT,
      0,
      &max_workgroup_count);

  constexpr std::size_t kMaxCommandCount =
      static_cast<std::size_t>(
          std::numeric_limits<GLsizei>::max());

  // ----------------------------------------------------------
  // Traverse eligible scene instances.
  // ----------------------------------------------------------

  for (const MeshInstance& instance : scene.instances()) {
    if (!instance.visible) {
      continue;
    }

    if (!assets.HasMesh(instance.asset_id)) {
      continue;
    }

    const MeshAsset& asset =
        assets.GetMesh(instance.asset_id);

    if (!pool.Contains(asset.geometry_handle)) {
      continue;
    }

    const GeometryAllocation& allocation =
        pool.GetAllocation(asset.geometry_handle);

    if (!allocation.HasClusters()) {
      continue;
    }

    const std::uint32_t cluster_count =
        allocation.cluster_count;

    if (cluster_count == 0) {
      continue;
    }

    // Validate the global indirect command count.
    if (cluster_count >
        kMaxCommandCount - command_count_) {
      throw std::overflow_error(
          "GPU scene indirect command count exceeds GLsizei");
    }

    // Number of compute workgroups required for this instance.
    const std::size_t instance_workgroup_count =
        1 + (cluster_count - 1) / kWorkgroupSize;

    if (workgroups_.size() + instance_workgroup_count >
        static_cast<std::size_t>(max_workgroup_count)) {
      throw std::runtime_error(
          "GPU scene exceeds maximum compute dispatch size");
    }

    // --------------------------------------------------------
    // Construct the GPU instance.
    // --------------------------------------------------------

    GpuInstance gpu_instance{};

    gpu_instance.model =
        instance.transform.GetMatrix();

    gpu_instance.first_cluster = CheckedUInt32(
        allocation.clusters.offset /
        sizeof(GpuCluster));

    gpu_instance.cluster_count = cluster_count;

    gpu_instance.first_index = CheckedUInt32(
        allocation.clustered_indices.offset /
        sizeof(std::uint32_t));

    gpu_instance.base_vertex = CheckedInt32(
        allocation.vertices.offset /
        sizeof(glm::vec3));

    gpu_instance.first_command =
        CheckedUInt32(command_count_);

    // Conservative bounding sphere transformation for TRS.
    const glm::vec3 scale =
        glm::abs(instance.transform.scale);

    gpu_instance.max_scale =
        std::max({scale.x, scale.y, scale.z});

    // GPU instance indices are dense and independent
    // of the CPU-side InstanceId.
    const std::uint32_t instance_id =
        CheckedUInt32(instances_.size());

    instances_.push_back(gpu_instance);

    // --------------------------------------------------------
    // Generate workgroup mapping.
    // --------------------------------------------------------

    for (std::size_t i = 0;
         i < instance_workgroup_count; ++i) {
      GpuWorkgroup workgroup{};

      workgroup.instance_id = instance_id;

      workgroup.first_local_cluster = CheckedUInt32(
          i * kWorkgroupSize);

      workgroups_.push_back(workgroup);
    }

    // Reserve a contiguous indirect command range
    // for the next instance.
    command_count_ += cluster_count;
  }

  // ----------------------------------------------------------
  // Upload CPU-generated scene data.
  // ----------------------------------------------------------

  instance_buffer_.Upload(instances_);

  workgroup_buffer_.Upload(workgroups_);

  // Draw metadata will be generated by the compute shader.
  // No CPU upload is necessary.
  draw_data_buffer_.Resize(command_count_);
}

// ------------------------------------------------------------
// GPU binding.
// ------------------------------------------------------------

void GpuScene::Bind() const {
  instance_buffer_.Bind(kInstanceBinding);

  workgroup_buffer_.Bind(kWorkgroupBinding);

  draw_data_buffer_.Bind(kDrawDataBinding);
}

void GpuScene::Unbind() const {
  instance_buffer_.Unbind(kInstanceBinding);

  workgroup_buffer_.Unbind(kWorkgroupBinding);

  draw_data_buffer_.Unbind(kDrawDataBinding);
}

// ------------------------------------------------------------
// Resource management.
// ------------------------------------------------------------

void GpuScene::Clear() {
  instances_.clear();
  workgroups_.clear();

  command_count_ = 0;

  instance_buffer_.Clear();
  workgroup_buffer_.Clear();
  draw_data_buffer_.Clear();
}

// ------------------------------------------------------------
// Memory statistics.
// ------------------------------------------------------------

std::size_t GpuScene::GetUsedMemory() const {
  return instance_buffer_.size_bytes() +
         workgroup_buffer_.size_bytes() +
         draw_data_buffer_.size_bytes();
}

std::size_t GpuScene::GetAllocatedMemory() const {
  return instance_buffer_.capacity_bytes() +
         workgroup_buffer_.capacity_bytes() +
         draw_data_buffer_.capacity_bytes();
}

}  // namespace renderer