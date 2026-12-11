#include "rendering/residency/residency_manager.h"

#include <stdexcept>

#include "geometry/payload/geometry_store.h"
#include "rendering/geometry/geometry_pool.h"

namespace renderer {

ResidencyManager::ResidencyManager(
    const GeometryStore& store,
    GeometryPool& pool)
    : store_(store),
      pool_(pool) {}

void ResidencyManager::BeginFrame(
    std::uint64_t frame_index) {
  frame_index_ = frame_index;

  pool_.CollectGarbage();
}

bool ResidencyManager::EnsureResident(
    GeometryId id) {
  // Already resident: reuse the existing allocation.
  const auto it = entries_.find(id);

  if (it != entries_.end()) {
    it->second.last_used_frame = frame_index_;
    return true;
  }

  // Retrieve the CPU-side payload.
  const GeometryPayloadView payload =
      store_.GetView(id);

  // Attempt physical allocation.
  const auto handle = pool_.TryUpload(payload);

  if (!handle.has_value()) {
    return false;
  }

  ResidencyEntry entry;

  entry.handle = *handle;
  entry.size_bytes = payload.size_bytes();
  entry.last_used_frame = frame_index_;

  // Register logical residency.
  try {
    const auto [entry_it, inserted] =
        entries_.emplace(id, entry);

    if (!inserted) {
      throw std::runtime_error(
          "Geometry already registered as resident");
    }

  } catch (...) {
    pool_.Release(*handle);
    throw;
  }

  resident_bytes_ += entry.size_bytes;

  return true;
}

bool ResidencyManager::IsResident(
    GeometryId id) const {
  return entries_.contains(id);
}

GeometryHandle ResidencyManager::GetHandle(
    GeometryId id) const {
  const auto it = entries_.find(id);

  if (it == entries_.end()) {
    return kInvalidGeometryHandle;
  }

  return it->second.handle;
}

bool ResidencyManager::Evict(
    GeometryId id) {
  const auto it = entries_.find(id);

  if (it == entries_.end()) {
    return false;
  }

  if (it->second.pinned) {
    return false;
  }

  pool_.Release(it->second.handle);

  resident_bytes_ -= it->second.size_bytes;

  entries_.erase(it);

  return true;
}

void ResidencyManager::Touch(
    GeometryId id) {
  const auto it = entries_.find(id);

  if (it != entries_.end()) {
    it->second.last_used_frame = frame_index_;
  }
}

void ResidencyManager::SetPinned(
    GeometryId id,
    bool pinned) {
  const auto it = entries_.find(id);

  if (it == entries_.end()) {
    throw std::runtime_error(
        "Cannot pin non-resident geometry");
  }

  it->second.pinned = pinned;
}

void ResidencyManager::Clear() {
  for (const auto& [id, entry] : entries_) {
    pool_.Release(entry.handle);
  }

  entries_.clear();
  resident_bytes_ = 0;
}

}  // namespace renderer