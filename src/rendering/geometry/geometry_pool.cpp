#include "rendering/geometry/geometry_pool.h"

#include <glm/glm.hpp>

#include <limits>
#include <stdexcept>
#include <vector>

#include "geometry/mesh.h"
#include "geometry/clustering/clustered_mesh.h"
#include "rendering/clustered/gpu_cluster.h"
#include <iostream>
namespace renderer {

Allocation AllocateOrThrow(
    FreeListAllocator& allocator,
    std::size_t size,
    std::size_t alignment,
    const char* error_message) {
  const auto allocation =
      allocator.Allocate(size, alignment);

  if (!allocation.has_value()) {
    throw std::runtime_error(error_message);
  }

  return *allocation;
}

std::uint32_t CheckedCount(std::size_t count) {
  if (count >
      std::numeric_limits<std::uint32_t>::max()) {
    throw std::overflow_error(
        "Geometry element count exceeds uint32_t");
      }

  return static_cast<std::uint32_t>(count);
 }
GeometryPool::GeometryPool(
   std::size_t vertex_capacity,
   std::size_t index_capacity,
   std::size_t cluster_capacity)
   : vertex_allocator_(vertex_capacity),
     index_allocator_(index_capacity),
     cluster_allocator_(cluster_capacity) {
  if (vertex_capacity == 0 ||
      index_capacity == 0 ||
      cluster_capacity == 0) {
    throw std::invalid_argument(
        "Geometry pool capacities must be nonzero");
      }

  const auto max_buffer_size =
      static_cast<std::size_t>(
          std::numeric_limits<GLsizeiptr>::max());

  if (vertex_capacity > max_buffer_size ||
      index_capacity > max_buffer_size ||
      cluster_capacity > max_buffer_size) {
    throw std::overflow_error(
        "Geometry pool capacity exceeds GLsizeiptr");
      }

  GLint64 max_storage_size = 0;

  glGetInteger64v(
      GL_MAX_SHADER_STORAGE_BLOCK_SIZE,
      &max_storage_size);

  if (cluster_capacity >
      static_cast<std::size_t>(max_storage_size)) {
    throw std::invalid_argument(
        "Cluster pool exceeds maximum SSBO size");
      }

  // Allocate physical GPU storage.
  vertex_buffer_.Allocate(
      vertex_capacity,
      nullptr,
      GL_DYNAMIC_DRAW);

  index_buffer_.Allocate(
      index_capacity,
      nullptr,
      GL_DYNAMIC_DRAW);

  cluster_buffer_.Allocate(
      cluster_capacity,
      nullptr,
      GL_DYNAMIC_DRAW);

  // Configure the shared VAO.
  vertex_array_.SetVertexBuffer(
      0,
      vertex_buffer_,
      0,
      sizeof(glm::vec3));

  vertex_array_.SetAttribute(
      0,          // Attribute location.
      0,          // Binding index.
      3,          // Number of components.
      GL_FLOAT,
      GL_FALSE,
      0);         // Relative offset.

  vertex_array_.SetIndexBuffer(index_buffer_);
}

GeometryPool::~GeometryPool() {
  for (auto& pending : pending_releases_) {
    if (pending.fence != nullptr) {
      glDeleteSync(pending.fence);
    }
  }
}
GeometryHandle GeometryPool::Upload(
    const Mesh& mesh) {
  const auto& geometry = mesh.geometry;

  std::vector<std::uint32_t> indices;

  indices.reserve(geometry.faces.size());

  for (int index : geometry.faces) {
    if (index < 0 ||
        static_cast<std::size_t>(index) >=
            geometry.positions.size()) {
      throw std::invalid_argument(
          "Invalid mesh vertex index");
            }

    indices.push_back(
        static_cast<std::uint32_t>(index));
  }

  return Upload(GeometryPayloadView{
      geometry.positions,
      indices
  });
}
GeometryHandle GeometryPool::Upload(
    GeometryPayloadView payload) {
  const auto handle = TryUpload(payload);

  if (!handle.has_value()) {
    throw std::runtime_error(
        "Geometry pool capacity exceeded");
  }

  return *handle;
}
std::optional<GeometryHandle> GeometryPool::TryUpload(
    GeometryPayloadView payload) {
  // Validate geometry.
  if (payload.empty()) {
    throw std::invalid_argument(
        "Cannot upload empty geometry");
  }

  if (payload.indices.size() % 3 != 0) {
    throw std::invalid_argument(
        "Geometry must contain triangles");
  }

  if (payload.positions.size() >
          std::numeric_limits<std::uint32_t>::max() ||
      payload.indices.size() >
          std::numeric_limits<std::uint32_t>::max()) {
    throw std::overflow_error(
        "Geometry exceeds supported size");
  }

  for (std::uint32_t index : payload.indices) {
    if (index >= payload.positions.size()) {
      throw std::invalid_argument(
          "Invalid local vertex index");
    }
  }

  GeometryAllocation allocation;

  allocation.vertex_count =
      static_cast<std::uint32_t>(
          payload.positions.size());

  allocation.index_count =
      static_cast<std::uint32_t>(
          payload.indices.size());

  // Allocate vertex storage.
  const auto vertices = vertex_allocator_.Allocate(
      payload.vertex_bytes(),
      sizeof(glm::vec3));

  if (!vertices.has_value()) {
    return std::nullopt;
  }

  allocation.vertices = *vertices;

  try {
    // Allocate index storage.
    const auto indices = index_allocator_.Allocate(
        payload.index_bytes(),
        sizeof(std::uint32_t));

    if (!indices.has_value()) {
      vertex_allocator_.Free(allocation.vertices);
      return std::nullopt;
    }

    allocation.indices = *indices;

    // Validate indirect draw offsets.
    const std::size_t base_vertex =
        allocation.vertices.offset /
        sizeof(glm::vec3);

    const std::size_t first_index =
        allocation.indices.offset /
        sizeof(std::uint32_t);

    if (base_vertex >
        std::numeric_limits<std::int32_t>::max()) {
      throw std::overflow_error(
          "Base vertex exceeds supported range");
    }

    if (first_index >
        std::numeric_limits<std::uint32_t>::max()) {
      throw std::overflow_error(
          "First index exceeds supported range");
    }

    if (next_handle_ ==
        std::numeric_limits<GeometryHandle>::max()) {
      throw std::overflow_error(
          "Geometry handle capacity exceeded");
    }

    // Upload vertex data.
    glNamedBufferSubData(
        vertex_buffer_.id(),
        static_cast<GLintptr>(
            allocation.vertices.offset),
        static_cast<GLsizeiptr>(
            allocation.vertices.size),
        payload.positions.data());

    // Upload index data.
    glNamedBufferSubData(
        index_buffer_.id(),
        static_cast<GLintptr>(
            allocation.indices.offset),
        static_cast<GLsizeiptr>(
            allocation.indices.size),
        payload.indices.data());

    // Register the allocation.
    const GeometryHandle handle = next_handle_;

    const auto [it, inserted] =
        allocations_.emplace(handle, allocation);

    if (!inserted) {
      throw std::runtime_error(
          "Geometry handle already exists");
    }

    ++next_handle_;

    return handle;

  } catch (...) {
    if (allocation.indices.IsValid()) {
      index_allocator_.Free(allocation.indices);
    }

    vertex_allocator_.Free(allocation.vertices);

    throw;
  }
}
/*
GeometryHandle GeometryPool::Upload(const Mesh& mesh) {
  const auto& positions = mesh.geometry.positions;
  const auto& faces = mesh.geometry.faces;

  if (positions.empty() || faces.empty()) {
    throw std::invalid_argument(
        "Cannot upload empty geometry");
  }

  if (faces.size() % 3 != 0) {
    throw std::invalid_argument(
        "Geometry must contain triangles");
  }

  GeometryAllocation allocation;

  allocation.vertex_count =
      CheckedCount(positions.size());

  allocation.index_count =
      CheckedCount(faces.size());

  // Convert signed CPU indices to unsigned GPU indices.
  std::vector<std::uint32_t> indices;
  indices.reserve(faces.size());

  for (const int index : faces) {
    if (index < 0 ||
        static_cast<std::size_t>(index) >=
            positions.size()) {
      throw std::runtime_error(
          "Invalid geometry index");
    }

    indices.push_back(
        static_cast<std::uint32_t>(index));
  }

  const std::size_t vertex_size =
      positions.size() * sizeof(glm::vec3);

  const std::size_t index_size =
      indices.size() * sizeof(std::uint32_t);

  if (next_handle_ == kInvalidGeometryHandle) {
    throw std::overflow_error(
        "Geometry handle space exhausted");
  }

  try {
    // Allocate vertex storage.
        allocation.vertices = AllocateOrThrow(
        vertex_allocator_,
        vertex_size,
        sizeof(glm::vec3),
        "Geometry pool vertex allocation failed");

    // Allocate index storage.
    allocation.indices = AllocateOrThrow(
        index_allocator_,
        index_size,
        sizeof(std::uint32_t),
        "Geometry pool index allocation failed");

    // Validate indirect draw offsets.
    const std::size_t first_vertex =
        allocation.vertices.offset /
        sizeof(glm::vec3);

    const std::size_t first_index =
        allocation.indices.offset /
        sizeof(std::uint32_t);

    if (first_vertex >
        std::numeric_limits<std::int32_t>::max()) {
      throw std::overflow_error(
          "Geometry base vertex exceeds int32_t");
    }

    if (first_index >
        std::numeric_limits<std::uint32_t>::max()) {
      throw std::overflow_error(
          "Geometry first index exceeds uint32_t");
    }

    // Upload positions.
    glNamedBufferSubData(
        vertex_buffer_.id(),
        allocation.vertices.offset,
        allocation.vertices.size,
        positions.data());

    // Upload original triangle indices.
    glNamedBufferSubData(
        index_buffer_.id(),
        allocation.indices.offset,
        allocation.indices.size,
        indices.data());

    // Register the allocation.
    const GeometryHandle handle = next_handle_;

    allocations_.emplace(handle, allocation);

    ++next_handle_;

    return handle;

  } catch (...) {
    // Roll back any successful allocations.
    FreeAllocation(allocation);
    throw;
  }
}
*/
void GeometryPool::UploadClusters(
    GeometryHandle handle,
    const ClusteredMesh& clustered_mesh) {
  auto& allocation = allocations_.at(handle);

  if (allocation.HasClusters()) {
    throw std::logic_error(
        "Geometry already has a clustered representation");
  }

  if (clustered_mesh.indices.empty() ||
      clustered_mesh.clusters.empty()) {
    throw std::invalid_argument(
        "Cannot upload empty clustered geometry");
  }

  const std::uint32_t index_count =
      CheckedCount(clustered_mesh.indices.size());

  const std::uint32_t cluster_count =
      CheckedCount(clustered_mesh.clusters.size());

  for (const auto index : clustered_mesh.indices) {
    if (index >= allocation.vertex_count) {
      throw std::runtime_error(
          "Invalid clustered geometry index");
    }
  }

  std::vector<GpuCluster> gpu_clusters;

  gpu_clusters.reserve(
      clustered_mesh.clusters.size());

  for (const Cluster& cluster :
       clustered_mesh.clusters) {
    const std::size_t first = cluster.first_index;
    const std::size_t count = cluster.index_count;

    if (first > clustered_mesh.indices.size() ||
        count > clustered_mesh.indices.size() - first ||
        count % 3 != 0) {
      throw std::runtime_error(
          "Invalid cluster index range");
    }

    GpuCluster gpu_cluster;

    gpu_cluster.center_x = cluster.sphere.center.x;
    gpu_cluster.center_y = cluster.sphere.center.y;
    gpu_cluster.center_z = cluster.sphere.center.z;
    gpu_cluster.radius = cluster.sphere.radius;

    // Keep the index offset local to this representation.
    gpu_cluster.first_index = cluster.first_index;
    gpu_cluster.index_count = cluster.index_count;

    gpu_clusters.push_back(gpu_cluster);
  }

  Allocation clustered_indices;
  Allocation clusters;

  try {
    clustered_indices = AllocateOrThrow(
        index_allocator_,
        clustered_mesh.indices.size() *
            sizeof(std::uint32_t),
        sizeof(std::uint32_t),
        "Clustered index allocation failed");

    clusters = AllocateOrThrow(
        cluster_allocator_,
        gpu_clusters.size() * sizeof(GpuCluster),
        sizeof(GpuCluster),
        "Cluster metadata allocation failed");

    const std::size_t first_index =
        clustered_indices.offset /
        sizeof(std::uint32_t);

    if (first_index >
            std::numeric_limits<std::uint32_t>::max() ||
        index_count >
            std::numeric_limits<std::uint32_t>::max() -
                first_index) {
      throw std::overflow_error(
          "Clustered index range exceeds uint32_t");
    }

    // Upload reordered indices.
    glNamedBufferSubData(
        index_buffer_.id(),
        clustered_indices.offset,
        clustered_indices.size,
        clustered_mesh.indices.data());

    // Upload cluster metadata.
    glNamedBufferSubData(
        cluster_buffer_.id(),
        clusters.offset,
        clusters.size,
        gpu_clusters.data());

    // Commit the allocations only after successful setup.
    allocation.clustered_indices = clustered_indices;
    allocation.clusters = clusters;

    allocation.clustered_index_count = index_count;
    allocation.cluster_count = cluster_count;

  } catch (...) {
    if (clustered_indices.IsValid()) {
      index_allocator_.Free(clustered_indices);
    }

    if (clusters.IsValid()) {
      cluster_allocator_.Free(clusters);
    }

    throw;
  }
}
void GeometryPool::Release(GeometryHandle handle) {
  const auto it = allocations_.find(handle);

  if (it == allocations_.end()) {
    throw std::invalid_argument(
        "Invalid geometry handle");
  }

  PendingRelease pending;

  pending.allocation = it->second;

  pending.fence = glFenceSync(
      GL_SYNC_GPU_COMMANDS_COMPLETE,
      0);

  if (pending.fence == nullptr) {
    throw std::runtime_error(
        "Failed to create geometry release fence");
  }

  try {
    pending_releases_.push_back(pending);
  } catch (...) {
    glDeleteSync(pending.fence);
    throw;
  }

  // The handle is immediately invalidated.
  allocations_.erase(it);
}
void GeometryPool::CollectGarbage() {
  auto it = pending_releases_.begin();

  while (it != pending_releases_.end()) {
    const GLenum result =
        glClientWaitSync(it->fence, 0, 0);

    if (result == GL_TIMEOUT_EXPIRED) {
      ++it;
      continue;
    }

    if (result == GL_WAIT_FAILED) {
      throw std::runtime_error(
          "Failed to poll geometry release fence");
    }

    FreeAllocation(it->allocation);

    glDeleteSync(it->fence);

    it = pending_releases_.erase(it);
  }
}
void GeometryPool::FreeAllocation(
    const GeometryAllocation& allocation) {
  if (allocation.vertices.IsValid()) {
    vertex_allocator_.Free(allocation.vertices);
  }

  if (allocation.indices.IsValid()) {
    index_allocator_.Free(allocation.indices);
  }

  if (allocation.clustered_indices.IsValid()) {
    index_allocator_.Free(
        allocation.clustered_indices);
  }

  if (allocation.clusters.IsValid()) {
    cluster_allocator_.Free(allocation.clusters);
  }
}
bool GeometryPool::Contains(
    GeometryHandle handle) const {
  return allocations_.contains(handle);
}

const GeometryAllocation& GeometryPool::GetAllocation(
    GeometryHandle handle) const {
  return allocations_.at(handle);
}

void GeometryPool::Bind() const {
  vertex_array_.Bind();
}

void GeometryPool::Unbind() const {
  vertex_array_.Unbind();
}

void GeometryPool::BindClusterMetadata(
    GLuint binding) const {
  glBindBufferBase(
      GL_SHADER_STORAGE_BUFFER,
      binding,
      cluster_buffer_.id());
}

std::size_t GeometryPool::GetCapacity() const {
  return vertex_allocator_.capacity() +
         index_allocator_.capacity() +
         cluster_allocator_.capacity();
}

std::size_t GeometryPool::GetUsedMemory() const {
  return vertex_allocator_.used_size() +
         index_allocator_.used_size() +
         cluster_allocator_.used_size();
}

std::size_t GeometryPool::GetFreeMemory() const {
  return vertex_allocator_.free_size() +
         index_allocator_.free_size() +
         cluster_allocator_.free_size();
}


}  // namespace