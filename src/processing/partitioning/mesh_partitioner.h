#ifndef RENDERER_GEOMETRY_CLUSTERING_MESH_PARTITIONER_H_
#define RENDERER_GEOMETRY_CLUSTERING_MESH_PARTITIONER_H_

#include <vector>

namespace renderer {

class Mesh;

struct PartitionSettings {
  int target_cluster_size = 256;
  bool connect_graph = true;
  float imbalance_tolerance = 1.05f;

  int seed = 42;
  int refinement_iterations = 10;
  int number_of_cuts = 1;
};

struct PartitionResult {
  std::vector<int> face_to_cluster;

  int cluster_count = 0;
  int edge_cut = 0;
};

class MeshPartitioner {
public:

  static PartitionResult Partition(
      const Mesh& mesh,
      const PartitionSettings& settings = {});

  static PartitionResult PartitionKWay(
      const Mesh& mesh,
      int partition_count,
      const PartitionSettings& settings = {});

    static void connectGraph(const Mesh& mesh, std::vector<std::vector<int>>& dualgraph);
};

}  // namespace renderer

#endif  // RENDERER_GEOMETRY_CLUSTERING_MESH_PARTITIONER_H_