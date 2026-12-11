#include <glm/glm.hpp>
#include "rendering/residency/gpu_residency_table.h"

#include <limits>
#include <stdexcept>

#include "rendering/geometry/geometry_allocation.h"

namespace renderer {

GpuGeometryId GpuResidencyTable::Register(
    GeometryId id) {
  if (id == kInvalidGeometryId) {
    throw std::invalid_argument(
        "Invalid geometry ID");
  }

  const auto it = geometry_to_gpu_.find(id);

  if (it != geometry_to_gpu_.end()) {
    return it->second;
  }

  if (entries_.size() >= kInvalidGpuGeometryId) {
    throw std::overflow_error(
        "GPU geometry ID capacity exceeded");
  }

  const auto gpu_id =
      static_cast<GpuGeometryId>(entries_.size());

  entries_.emplace_back();

  try {
    geometry_to_gpu_.emplace(id, gpu_id);
  } catch (...) {
    entries_.pop_back();
    throw;
  }

  dirty_ = true;

  return gpu_id;
}

bool GpuResidencyTable::Contains(
    GeometryId id) const {
  return geometry_to_gpu_.contains(id);
}

GpuGeometryId GpuResidencyTable::GetGpuId(
    GeometryId id) const {
  const auto it = geometry_to_gpu_.find(id);

  if (it == geometry_to_gpu_.end()) {
    throw std::out_of_range(
        "Geometry not registered in residency table");
  }

  return it->second;
}

void GpuResidencyTable::SetResident(
    GeometryId id,
    const GeometryAllocation& allocation) {
  const GpuGeometryId gpu_id = GetGpuId(id);

  if (!allocation.vertices.IsValid() ||
      !allocation.indices.IsValid() ||
      allocation.index_count == 0) {
    throw std::invalid_argument(
        "Invalid geometry allocation");
  }

  const std::size_t first_index =
      allocation.indices.offset /
      sizeof(std::uint32_t);

  const std::size_t base_vertex =
      allocation.vertices.offset /
      sizeof(glm::vec3);

  if (first_index >
      std::numeric_limits<std::uint32_t>::max()) {
    throw std::overflow_error(
        "First index exceeds supported range");
  }

  if (base_vertex >
      std::numeric_limits<std::int32_t>::max()) {
    throw std::overflow_error(
        "Base vertex exceeds supported range");
  }

  GpuResidencyEntry& entry = entries_[gpu_id];

  entry.first_index =
      static_cast<std::uint32_t>(first_index);

  entry.base_vertex =
      static_cast<std::int32_t>(base_vertex);

  entry.index_count = allocation.index_count;
  entry.resident = 1;

  dirty_ = true;
}

void GpuResidencyTable::SetNonResident(
    GeometryId id) {
  const GpuGeometryId gpu_id = GetGpuId(id);

  entries_[gpu_id] = GpuResidencyEntry{};

  dirty_ = true;
}

void GpuResidencyTable::Upload() {
  if (!dirty_) {
    return;
  }

  buffer_.Upload(entries_);

  dirty_ = false;
}

void GpuResidencyTable::Bind() const {
  buffer_.Bind(kBinding);
}

void GpuResidencyTable::Unbind() const {
  buffer_.Unbind(kBinding);
}

void GpuResidencyTable::Clear() {
  geometry_to_gpu_.clear();
  entries_.clear();

  buffer_.Clear();

  dirty_ = false;
}

}  // namespace renderer