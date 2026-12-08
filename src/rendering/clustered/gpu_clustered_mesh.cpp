#include "rendering/clustered/gpu_clustered_mesh.h"

#include <limits>
#include <stdexcept>
#include <vector>

#include "geometry/clustering/clustered_mesh.h"
#include "geometry/mesh.h"
#include "rendering/clustered/gpu_cluster.h"

namespace renderer {

GpuClusteredMesh::GpuClusteredMesh(const Mesh& mesh,
                                   const ClusteredMesh& clustered_mesh) {
  const auto& positions = mesh.geometry.positions;
  const auto& indices = clustered_mesh.indices;

  if (positions.empty() || indices.empty()) {
    throw std::invalid_argument("Empty clustered mesh");
  }

  constexpr auto kMaxCount =
      static_cast<std::size_t>(std::numeric_limits<GLsizei>::max());

  if (indices.size() > kMaxCount ||
      clustered_mesh.clusters.size() > kMaxCount) {
    throw std::overflow_error("Clustered mesh is too large");
  }

  index_count_ = static_cast<GLsizei>(indices.size());

  cluster_count_ = static_cast<GLsizei>(clustered_mesh.clusters.size());

  // Original vertex positions.
  vertex_buffer_.Allocate(positions.size() * sizeof(glm::vec3),
                          positions.data());

  // Reordered index buffer.
  index_buffer_.Allocate(indices.size() * sizeof(std::uint32_t),
                         indices.data());

  vertex_array_.SetVertexBuffer(0, vertex_buffer_, 0, sizeof(glm::vec3));

  vertex_array_.SetAttribute(0, 0, 3, GL_FLOAT, GL_FALSE, 0);

  vertex_array_.SetIndexBuffer(index_buffer_);

  // Upload GPU cluster metadata.
  std::vector<GpuCluster> gpu_clusters;

  gpu_clusters.reserve(clustered_mesh.clusters.size());

  for (const Cluster& cluster : clustered_mesh.clusters) {
    GpuCluster gpu_cluster;

    gpu_cluster.center_x = cluster.sphere.center.x;
    gpu_cluster.center_y = cluster.sphere.center.y;
    gpu_cluster.center_z = cluster.sphere.center.z;
    gpu_cluster.radius = cluster.sphere.radius;

    gpu_cluster.first_index = cluster.first_index;
    gpu_cluster.index_count = cluster.index_count;

    gpu_clusters.push_back(gpu_cluster);
  }

  if (!gpu_clusters.empty()) {
    cluster_buffer_.Allocate(gpu_clusters.size() * sizeof(GpuCluster),
                             gpu_clusters.data(), GL_STATIC_DRAW);
  }
}
void GpuClusteredMesh::BindClusterMetadata(GLuint binding) const {
  glBindBufferBase(GL_SHADER_STORAGE_BUFFER, binding, cluster_buffer_.id());
}
void GpuClusteredMesh::Bind() const { vertex_array_.Bind(); }

void GpuClusteredMesh::Unbind() const { glBindVertexArray(0); }

}  // namespace renderer