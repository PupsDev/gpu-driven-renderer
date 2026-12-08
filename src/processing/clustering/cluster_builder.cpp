#include "processing/clustering/cluster_builder.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

#include "geometry/mesh.h"
#include "processing/partitioning/mesh_partitioner.h"

namespace renderer {

ClusteredMesh ClusterBuilder::Build(
    const Mesh& mesh,
    const PartitionResult& partition) {
  const Geometry& geometry = mesh.geometry;
  const int face_count = geometry.nFaces;

  if (partition.face_to_cluster.size() !=
      static_cast<std::size_t>(face_count)) {
    throw std::invalid_argument(
        "Invalid face-to-cluster mapping");
  }

  if (face_count == 0) {
    return {};
  }

  if (partition.cluster_count <= 0 ||
      partition.cluster_count > face_count) {
    throw std::invalid_argument(
        "Invalid cluster count");
  }

  if (geometry.faces.size() >
      std::numeric_limits<std::uint32_t>::max()) {
    throw std::overflow_error(
        "Cluster index buffer is too large");
  }

  ClusteredMesh result;

  result.face_to_cluster = partition.face_to_cluster;
  result.clusters.resize(partition.cluster_count);
  result.indices.resize(geometry.faces.size());

  // 1. Count indices per cluster.
  for (int face = 0; face < face_count; ++face) {
    const int cluster_id = partition.face_to_cluster[face];

    if (cluster_id < 0 ||
        cluster_id >= partition.cluster_count) {
      throw std::out_of_range("Invalid cluster ID");
    }

    result.clusters[cluster_id].index_count += 3;
  }

  // 2. Compute prefix sums.
  std::uint32_t offset = 0;

  for (Cluster& cluster : result.clusters) {
    cluster.first_index = offset;
    offset += cluster.index_count;
  }

  // 3. Initialize write cursors.
  std::vector<std::uint32_t> cursors(
      partition.cluster_count);

  for (int i = 0; i < partition.cluster_count; ++i) {
    cursors[i] = result.clusters[i].first_index;
  }

  // 4. Reorder triangles and compute bounds.
  for (int face = 0; face < face_count; ++face) {
    const int cluster_id =
        partition.face_to_cluster[face];

    Cluster& cluster = result.clusters[cluster_id];

    for (int corner = 0; corner < 3; ++corner) {
      const int vertex_id = geometry.F(face, corner);

      if (vertex_id < 0 ||
          static_cast<std::size_t>(vertex_id) >=
              geometry.positions.size()) {
        throw std::out_of_range("Invalid vertex index");
      }

      result.indices[cursors[cluster_id]++] =
          static_cast<std::uint32_t>(vertex_id);

      cluster.bounds.Expand(
          geometry.positions[vertex_id]);

    }

  }
  // 5. Compute cluster bounding spheres.
  for (Cluster& cluster : result.clusters) {
    if (cluster.index_count == 0 ||
        !cluster.bounds.IsValid()) {
      continue;
        }

    cluster.sphere.center = cluster.bounds.GetCenter();

    float radius_squared = 0.0f;

    const std::uint32_t end =
        cluster.first_index + cluster.index_count;

    for (std::uint32_t i = cluster.first_index;
         i < end; ++i) {
      const std::uint32_t vertex_id = result.indices[i];

      const glm::vec3 offset =
          geometry.positions[vertex_id] -
          cluster.sphere.center;

      radius_squared = std::max(
          radius_squared,
          glm::dot(offset, offset));
         }

    cluster.sphere.radius = std::sqrt(radius_squared);
  }

  return result;
}

}  // namespace renderer