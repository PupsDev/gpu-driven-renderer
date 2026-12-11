#ifndef RENDERER_GEOMETRY_PAYLOAD_GEOMETRY_STORE_H_
#define RENDERER_GEOMETRY_PAYLOAD_GEOMETRY_STORE_H_

#include <cstddef>
#include <unordered_map>
#include <vector>

#include "geometry/payload/geometry_id.h"
#include "geometry/payload/geometry_payload.h"

namespace renderer {

class GeometryStore {
public:
  GeometryStore() = default;

  GeometryStore(const GeometryStore&) = delete;
  GeometryStore& operator=(const GeometryStore&) = delete;

  // Registration.
  GeometryId Register(GeometryPayload&& payload);

  std::vector<GeometryId> RegisterBatch(
      std::vector<GeometryPayload>&& payloads);

  // Access.
  [[nodiscard]] bool Contains(GeometryId id) const;

  [[nodiscard]] const GeometryPayload& Get(
      GeometryId id) const;

  [[nodiscard]] GeometryPayloadView GetView(
      GeometryId id) const;

  // Resource management.
  void Remove(GeometryId id);
  void Clear();
  void Reserve(std::size_t count);

  // Statistics.
  [[nodiscard]] std::size_t size() const {
    return payloads_.size();
  }

  [[nodiscard]] bool empty() const {
    return payloads_.empty();
  }

  [[nodiscard]] std::size_t GetMemorySize() const {
    return memory_size_;
  }

  [[nodiscard]] std::size_t GetAllocatedMemory() const {
    return allocated_memory_;
  }

private:
  std::unordered_map<GeometryId, GeometryPayload> payloads_;

  GeometryId next_id_ = 1;

  std::size_t memory_size_ = 0;
  std::size_t allocated_memory_ = 0;
};

}  // namespace renderer

#endif