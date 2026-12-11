#include "geometry/payload/geometry_payload_builder.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <unordered_map>

#include "geometry/mesh.h"
#include "geometry/clustering/clustered_mesh.h"

namespace renderer {

namespace {

constexpr std::uint32_t kInvalidVertex =
    std::numeric_limits<std::uint32_t>::max();

std::span<const std::uint32_t> GetClusterIndices(
    const ClusteredMesh& clustered_mesh,
    std::uint32_t cluster_id) {
  if (cluster_id >= clustered_mesh.clusters.size()) {
    throw std::out_of_range("Invalid cluster ID");
  }

  const Cluster& cluster =
      clustered_mesh.clusters[cluster_id];

  const std::span<const std::uint32_t> indices(
      clustered_mesh.indices);

  if (cluster.first_index > indices.size() ||
      cluster.index_count >
          indices.size() - cluster.first_index) {
    throw std::runtime_error(
        "Invalid cluster index range");
  }

  if (cluster.index_count == 0 ||
      cluster.index_count % 3 != 0) {
    throw std::runtime_error(
        "Invalid cluster triangle count");
  }

  return indices.subspan(
      cluster.first_index,
      cluster.index_count);
}

}  // namespace

// ------------------------------------------------------------
// Complete mesh.
// ------------------------------------------------------------

GeometryPayload GeometryPayloadBuilder::FromMesh(
    const Mesh& mesh) {
  GeometryPayload payload;

  payload.positions = mesh.geometry.positions;

  const auto& faces = mesh.geometry.faces;

  if (faces.size() % 3 != 0) {
    throw std::invalid_argument(
        "Mesh must contain triangles");
  }

  payload.indices.reserve(faces.size());

  for (int index : faces) {
    if (index < 0 ||
        static_cast<std::size_t>(index) >=
            payload.positions.size()) {
      throw std::invalid_argument(
          "Invalid mesh vertex index");
    }

    payload.indices.push_back(
        static_cast<std::uint32_t>(index));
  }

  return payload;
}

// ------------------------------------------------------------
// Arbitrary indexed geometry.
// ------------------------------------------------------------

GeometryPayload GeometryPayloadBuilder::FromIndices(
    std::span<const glm::vec3> positions,
    std::span<const std::uint32_t> indices) {
  if (indices.size() % 3 != 0) {
    throw std::invalid_argument(
        "Geometry must contain triangles");
  }

  GeometryPayload payload;

  const std::size_t max_vertices = std::min( indices.size() / 4, positions.size());

  payload.positions.reserve(max_vertices);
  payload.indices.reserve(indices.size());

  std::unordered_map<
      std::uint32_t,
      std::uint32_t> global_to_local;

  global_to_local.reserve(max_vertices);

  for (std::uint32_t global_index : indices) {
    if (global_index >= positions.size()) {
      throw std::invalid_argument(
          "Invalid global vertex index");
    }

    if (payload.positions.size() >= kInvalidVertex) {
      throw std::overflow_error(
          "Too many payload vertices");
    }

    const auto [it, inserted] =
        global_to_local.try_emplace(
            global_index,
            static_cast<std::uint32_t>(
                payload.positions.size()));

    if (inserted) {
      payload.positions.push_back(
          positions[global_index]);
    }

    payload.indices.push_back(it->second);
  }

  return payload;
}

// ------------------------------------------------------------
// Single cluster.
// ------------------------------------------------------------

GeometryPayload GeometryPayloadBuilder::FromCluster(
    const Mesh& mesh,
    const ClusteredMesh& clustered_mesh,
    std::uint32_t cluster_id) {
  return FromIndices(
      mesh.geometry.positions,
      GetClusterIndices(
          clustered_mesh,
          cluster_id));
}

// ------------------------------------------------------------
// All clusters.
// ------------------------------------------------------------

std::vector<GeometryPayload>
GeometryPayloadBuilder::FromClusters(
    const Mesh& mesh,
    const ClusteredMesh& clustered_mesh) {
  const auto& positions = mesh.geometry.positions;

  const std::size_t cluster_count =
      clustered_mesh.clusters.size();

  if (cluster_count > kInvalidVertex) {
    throw std::overflow_error(
        "Too many clusters");
  }

  std::vector<GeometryPayload> payloads;
  payloads.reserve(cluster_count);

  // Reusable dense global-to-local mapping.
  std::vector<std::uint32_t> global_to_local(
      positions.size(),
      kInvalidVertex);

  // Track only the entries modified by the current cluster.
  std::vector<std::uint32_t> touched_vertices;

  for (std::size_t c = 0; c < cluster_count; ++c) {
    const auto indices = GetClusterIndices(
        clustered_mesh,
        static_cast<std::uint32_t>(c));

    GeometryPayload payload;

    payload.positions.reserve(
        std::min(indices.size(), positions.size()));

    payload.indices.reserve(indices.size());

    touched_vertices.clear();

    for (std::uint32_t global_index : indices) {
      if (global_index >= positions.size()) {
        throw std::invalid_argument(
            "Invalid global vertex index");
      }

      std::uint32_t& local_index =
          global_to_local[global_index];

      if (local_index == kInvalidVertex) {
        if (payload.positions.size() >= kInvalidVertex) {
          throw std::overflow_error(
              "Too many payload vertices");
        }

        local_index =
            static_cast<std::uint32_t>(
                payload.positions.size());

        payload.positions.push_back(
            positions[global_index]);

        touched_vertices.push_back(global_index);
      }

      payload.indices.push_back(local_index);
    }

    // Reset only the vertices used by this cluster.
    for (std::uint32_t global_index : touched_vertices) {
      global_to_local[global_index] =
          kInvalidVertex;
    }
    payload.positions.shrink_to_fit();
    payloads.push_back(std::move(payload));
  }

  return payloads;
}

}  // namespace renderer