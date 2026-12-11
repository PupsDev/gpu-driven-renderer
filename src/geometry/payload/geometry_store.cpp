#include "geometry/payload/geometry_store.h"

#include <limits>
#include <stdexcept>
#include <utility>

namespace renderer {
namespace {

std::size_t GetPayloadAllocatedMemory(
    const GeometryPayload& payload) {
  return
      payload.positions.capacity() * sizeof(glm::vec3) +
      payload.indices.capacity() * sizeof(std::uint32_t);
}

}  // namespace

GeometryId GeometryStore::Register(
    GeometryPayload&& payload) {
  if (!payload.IsValid()) {
    throw std::invalid_argument(
        "Cannot register invalid geometry payload");
  }

  if (next_id_ ==
      std::numeric_limits<GeometryId>::max()) {
    throw std::overflow_error(
        "Geometry ID capacity exceeded");
  }

  const GeometryId id = next_id_;

  payload.id = id;

  const std::size_t memory_size =
      payload.size_bytes();

  const std::size_t allocated_memory =
      GetPayloadAllocatedMemory(payload);

  const auto [it, inserted] =
      payloads_.emplace(id, std::move(payload));

  if (!inserted) {
    throw std::runtime_error(
        "Geometry ID already registered");
  }

  ++next_id_;

  memory_size_ += memory_size;
  allocated_memory_ += allocated_memory;

  return id;
}

std::vector<GeometryId> GeometryStore::RegisterBatch(
    std::vector<GeometryPayload>&& payloads) {
  std::vector<GeometryId> ids;
  ids.reserve(payloads.size());

  Reserve(size() + payloads.size());

  try {
    for (GeometryPayload& payload : payloads) {
      ids.push_back(Register(std::move(payload)));
    }
  } catch (...) {
    for (GeometryId id : ids) {
      Remove(id);
    }

    throw;
  }

  return ids;
}
bool GeometryStore::Contains(GeometryId id) const {
  return payloads_.contains(id);
}

const GeometryPayload& GeometryStore::Get(
    GeometryId id) const {
  const auto it = payloads_.find(id);

  if (it == payloads_.end()) {
    throw std::out_of_range(
        "Geometry payload not found");
  }

  return it->second;
}

GeometryPayloadView GeometryStore::GetView(
    GeometryId id) const {
  return Get(id).View();
}

void GeometryStore::Remove(GeometryId id) {
  const auto it = payloads_.find(id);

  if (it == payloads_.end()) {
    return;
  }

  memory_size_ -= it->second.size_bytes();

  allocated_memory_ -=
      GetPayloadAllocatedMemory(it->second);

  payloads_.erase(it);
}

void GeometryStore::Clear() {
  payloads_.clear();

  memory_size_ = 0;
  allocated_memory_ = 0;

  // Do not reset next_id_.
  // Previously issued IDs must not be reused.
}

void GeometryStore::Reserve(std::size_t count) {
  payloads_.reserve(count);
}

}  // namespace renderer