#ifndef RENDERER_GEOMETRY_CLUSTERING_CLUSTERED_MESH_H_
#define RENDERER_GEOMETRY_CLUSTERING_CLUSTERED_MESH_H_

#include <cstdint>
#include <vector>

#include "geometry/clustering/cluster.h"

namespace renderer {

struct ClusteredMesh {
  std::vector<std::uint32_t> indices;
  std::vector<Cluster> clusters;

  // Mapping between original faces and clusters.
  std::vector<int> face_to_cluster;
};

}  // namespace renderer

#endif