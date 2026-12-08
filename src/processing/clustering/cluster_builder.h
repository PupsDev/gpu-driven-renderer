#ifndef RENDERER_PROCESSING_CLUSTERING_CLUSTER_BUILDER_H_
#define RENDERER_PROCESSING_CLUSTERING_CLUSTER_BUILDER_H_

#include "geometry/clustering/clustered_mesh.h"

namespace renderer {

class Mesh;
struct PartitionResult;

class ClusterBuilder {
public:
  static ClusteredMesh Build(
      const Mesh& mesh,
      const PartitionResult& partition);
};

}  // namespace renderer

#endif