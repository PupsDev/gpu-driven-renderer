#ifndef RENDERER_GEOMETRY_PAYLOAD_GEOMETRY_PAYLOAD_BUILDER_H_
#define RENDERER_GEOMETRY_PAYLOAD_GEOMETRY_PAYLOAD_BUILDER_H_

#include <cstdint>
#include <span>
#include <vector>

#include "geometry/payload/geometry_payload.h"

namespace renderer {

class Mesh;
struct ClusteredMesh;

class GeometryPayloadBuilder {
public:
  static GeometryPayload FromMesh(
      const Mesh& mesh);

  static GeometryPayload FromCluster(
      const Mesh& mesh,
      const ClusteredMesh& clustered_mesh,
      std::uint32_t cluster_id);

  static std::vector<GeometryPayload> FromClusters(
      const Mesh& mesh,
      const ClusteredMesh& clustered_mesh);

  static GeometryPayload FromIndices(
      std::span<const glm::vec3> positions,
      std::span<const std::uint32_t> indices);
};

}  // namespace renderer

#endif