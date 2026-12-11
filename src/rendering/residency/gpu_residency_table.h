#ifndef RENDERER_RENDERING_RESIDENCY_GPU_RESIDENCY_TABLE_H_
#define RENDERER_RENDERING_RESIDENCY_GPU_RESIDENCY_TABLE_H_

#include <cstddef>
#include <unordered_map>
#include <vector>

#include "geometry/payload/geometry_id.h"
#include "graphics/storage_buffer.h"
#include "rendering/residency/gpu_geometry_id.h"
#include "rendering/residency/gpu_residency_entry.h"

namespace renderer {

struct GeometryAllocation;

class GpuResidencyTable {
public:
  static constexpr GLuint kBinding = 6;

  GpuResidencyTable() = default;

  GpuResidencyTable(const GpuResidencyTable&) = delete;
  GpuResidencyTable& operator=(
      const GpuResidencyTable&) = delete;

  // Logical geometry registration.
  GpuGeometryId Register(GeometryId id);

  [[nodiscard]] bool Contains(GeometryId id) const;

  [[nodiscard]] GpuGeometryId GetGpuId(
      GeometryId id) const;

  // Residency updates.
  void SetResident(
      GeometryId id,
      const GeometryAllocation& allocation);

  void SetNonResident(GeometryId id);

  // GPU synchronization.
  void Upload();

  void Bind() const;
  void Unbind() const;

  void Clear();

  [[nodiscard]] std::size_t size() const {
    return entries_.size();
  }

  [[nodiscard]] std::size_t GetMemorySize() const {
    return entries_.size() * sizeof(GpuResidencyEntry);
  }

private:
  std::unordered_map<GeometryId, GpuGeometryId>
      geometry_to_gpu_;

  std::vector<GpuResidencyEntry> entries_;

  StorageBuffer<GpuResidencyEntry> buffer_;

  bool dirty_ = false;
};

}  // namespace renderer

#endif