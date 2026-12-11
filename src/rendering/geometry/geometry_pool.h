#ifndef RENDERER_RENDERING_GEOMETRY_GEOMETRY_POOL_H_
#define RENDERER_RENDERING_GEOMETRY_GEOMETRY_POOL_H_

#include <cstddef>
#include <unordered_map>
#include <vector>

#include "graphics/allocators/free_list_allocator.h"
#include "graphics/buffer.h"
#include "graphics/vertex_array.h"
#include "rendering/geometry/geometry_allocation.h"
#include "rendering/geometry/geometry_handle.h"
#include "geometry/payload/geometry_payload.h"
#include <optional>
namespace renderer {

class Mesh;
struct ClusteredMesh;

class GeometryPool {
 public:
  // All capacities are expressed in bytes.
  GeometryPool(std::size_t vertex_capacity,
               std::size_t index_capacity,
               std::size_t cluster_capacity);

  ~GeometryPool();

  GeometryPool(const GeometryPool&) = delete;
  GeometryPool& operator=(const GeometryPool&) = delete;

  // Upload conventional geometry.
  [[nodiscard]] GeometryHandle Upload(const Mesh& mesh);

  // Throws if the geometry cannot be allocated.
  GeometryHandle Upload(GeometryPayloadView payload);

  // Returns std::nullopt if there is insufficient space.
  [[nodiscard]]
  std::optional<GeometryHandle> TryUpload(
      GeometryPayloadView payload);

  [[nodiscard]]
  std::optional<GeometryHandle> TryUpload(
      const GeometryPayload& payload) {
    return TryUpload(payload.View());
  }

  GeometryHandle Upload(
      const GeometryPayload& payload) {
    return Upload(payload.View());
  }

  // Add clustered geometry to an existing allocation.
  void UploadClusters(
      GeometryHandle handle,
      const ClusteredMesh& clustered_mesh);

  // Schedule an allocation for release.
  void Release(GeometryHandle handle);

  // Reclaim allocations no longer used by the GPU.
  void CollectGarbage();

  [[nodiscard]] bool Contains(
      GeometryHandle handle) const;

  [[nodiscard]] const GeometryAllocation& GetAllocation(
      GeometryHandle handle) const;

  // Bind the shared geometry VAO.
  void Bind() const;
  void Unbind() const;

  // Bind the global cluster metadata buffer.
  void BindClusterMetadata(GLuint binding) const;

  [[nodiscard]] std::size_t GetCapacity() const;
  [[nodiscard]] std::size_t GetUsedMemory() const;
  [[nodiscard]] std::size_t GetFreeMemory() const;

  [[nodiscard]] std::size_t allocation_count() const {
    return allocations_.size();
  }

  [[nodiscard]] std::size_t pending_release_count() const {
    return pending_releases_.size();
  }

  [[nodiscard]] const FreeListAllocator&
  vertex_allocator() const {
    return vertex_allocator_;
  }

  [[nodiscard]] const FreeListAllocator&
  index_allocator() const {
    return index_allocator_;
  }

  [[nodiscard]] const FreeListAllocator&
  cluster_allocator() const {
    return cluster_allocator_;
  }

 private:
  struct PendingRelease {
    GeometryAllocation allocation;
    GLsync fence = nullptr;
  };

  void FreeAllocation(
      const GeometryAllocation& allocation);

  Buffer vertex_buffer_;
  Buffer index_buffer_;
  Buffer cluster_buffer_;

  FreeListAllocator vertex_allocator_;
  FreeListAllocator index_allocator_;
  FreeListAllocator cluster_allocator_;

  VertexArray vertex_array_;

  std::unordered_map<
      GeometryHandle,
      GeometryAllocation> allocations_;

  std::vector<PendingRelease> pending_releases_;

  GeometryHandle next_handle_ = 1;
};

}  // namespace renderer

#endif