#ifndef RENDERER_RENDERING_RESIDENCY_RESIDENCY_MANAGER_H_
#define RENDERER_RENDERING_RESIDENCY_RESIDENCY_MANAGER_H_

#include <cstddef>
#include <cstdint>
#include <unordered_map>

#include "geometry/payload/geometry_id.h"
#include "rendering/geometry/geometry_handle.h"
#include "rendering/residency/residency_entry.h"

namespace renderer {

class GeometryStore;
class GeometryPool;

class ResidencyManager {
public:
  ResidencyManager(
      const GeometryStore& store,
      GeometryPool& pool);

  ResidencyManager(const ResidencyManager&) = delete;
  ResidencyManager& operator=(
      const ResidencyManager&) = delete;

  // Frame management.
  void BeginFrame(std::uint64_t frame_index);

  // Residency management.
  [[nodiscard]] bool EnsureResident(GeometryId id);

  [[nodiscard]] bool IsResident(GeometryId id) const;

  [[nodiscard]] GeometryHandle GetHandle(
      GeometryId id) const;

  bool Evict(GeometryId id);

  void Clear();

  // Usage tracking.
  void Touch(GeometryId id);

  void SetPinned(GeometryId id, bool pinned);

  // Statistics.
  [[nodiscard]] std::size_t resident_count() const {
    return entries_.size();
  }

  [[nodiscard]] std::size_t resident_bytes() const {
    return resident_bytes_;
  }

  [[nodiscard]] std::uint64_t frame_index() const {
    return frame_index_;
  }

private:
  const GeometryStore& store_;
  GeometryPool& pool_;

  std::unordered_map<GeometryId, ResidencyEntry>
      entries_;

  std::uint64_t frame_index_ = 0;

  std::size_t resident_bytes_ = 0;
};

}  // namespace renderer

#endif