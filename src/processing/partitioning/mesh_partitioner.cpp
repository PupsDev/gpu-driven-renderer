#include "processing/partitioning/mesh_partitioner.h"

#include <core/profilling/scoped_timer.h>
#include <metis.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include "geometry/mesh.h"
#include "pg_bvh.h"

namespace renderer {

namespace {

struct CsrGraph {
  std::vector<idx_t> xadj;
  std::vector<idx_t> adjncy;
};

CsrGraph BuildCsr(const std::vector<std::vector<int>>& dual_graph) {
  CsrGraph graph;

  const std::size_t node_count = dual_graph.size();

  graph.xadj.resize(node_count + 1);
  graph.xadj[0] = 0;

  // Compute offsets.
  for (std::size_t i = 0; i < node_count; ++i) {
    const std::size_t degree = dual_graph[i].size();

    if (degree > static_cast<std::size_t>(std::numeric_limits<idx_t>::max() -
                                          graph.xadj[i])) {
      throw std::overflow_error("METIS adjacency overflow");
    }

    graph.xadj[i + 1] = graph.xadj[i] + static_cast<idx_t>(degree);
  }

  graph.adjncy.reserve(graph.xadj.back());

  // Flatten adjacency lists.
  for (const auto& neighbors : dual_graph) {
    for (int neighbor : neighbors) {
      graph.adjncy.push_back(static_cast<idx_t>(neighbor));
    }
  }

  return graph;
}

}  // namespace
void MeshPartitioner::connectGraph(const Mesh& mesh, std::vector<std::vector<int>>& dualgraph)
{
    ProximityGraph pg;

    std::vector<glm::vec3> centroids;

    const auto& V = mesh.geometry.positions;
    const auto& F = mesh.geometry.faces;

    centroids.reserve(F.size() / 3);

    for (size_t i = 0; i + 2 < F.size(); i += 3)
    {
        const glm::vec3& a = V[F[i]];
        const glm::vec3& b = V[F[i + 1]];
        const glm::vec3& c = V[F[i + 2]];

        centroids.push_back((a + b + c) / 3.0f);
    }
    auto result = pg.build(centroids, mesh.adjacency.dual_graph);
    dualgraph = result.adjacency;
}
PartitionResult MeshPartitioner::Partition(const Mesh& mesh,
                                           const PartitionSettings& settings) {
  if (settings.target_cluster_size <= 0) {
    throw std::invalid_argument("Target cluster size must be positive");
  }

  const int face_count = mesh.geometry.nFaces;

  if (face_count == 0) {
    return {};
  }

  const int target = settings.target_cluster_size;

  // Ceiling division without integer addition overflow.
  const int partition_count = 1 + (face_count - 1) / target;

  return PartitionKWay(mesh, partition_count, settings);
}

PartitionResult MeshPartitioner::PartitionKWay(
    const Mesh& mesh, int partition_count, const PartitionSettings& settings) {
  const int face_count = mesh.geometry.nFaces;

  if (face_count == 0) {
    return {};
  }

  if (partition_count <= 0 || partition_count > face_count) {
    throw std::invalid_argument("Invalid partition count");
  }

  PartitionResult result;

  result.face_to_cluster.resize(face_count, 0);

  // Trivial partition.
  if (partition_count == 1) {
    result.cluster_count = 1;
    return result;
  }

  // One triangle per partition.
  if (partition_count == face_count) {
    for (int i = 0; i < face_count; ++i) {
      result.face_to_cluster[i] = i;
    }

    result.cluster_count = face_count;

    // Compute edge cut from the dual graph.
    if (mesh.adjacency.dual_graph.size() !=
        static_cast<std::size_t>(face_count)) {
      throw std::runtime_error("Mesh dual graph has not been built");
    }

    for (int i = 0; i < face_count; ++i) {
      for (int neighbor : mesh.adjacency.dual_graph[i]) {
        if (neighbor > i) {
          ++result.edge_cut;
        }
      }
    }

    return result;
  }

  auto dual_graph = mesh.adjacency.dual_graph;
  if(settings.connect_graph)
  {
      connectGraph(mesh, dual_graph);
  }


  if (dual_graph.size() != static_cast<std::size_t>(face_count)) {
    throw std::runtime_error("Mesh dual graph has not been built");
  }

  CsrGraph graph;
  {
    ScopedTimer timer("Build CSR");
    graph = BuildCsr(dual_graph);
  }

  // METIS parameters.
  idx_t nvtxs = static_cast<idx_t>(face_count);
  idx_t ncon = 1;
  idx_t nparts = static_cast<idx_t>(partition_count);

  idx_t objective = 0;

  std::vector<idx_t> partition(face_count);

  idx_t options[METIS_NOPTIONS];

  METIS_SetDefaultOptions(options);

  options[METIS_OPTION_NUMBERING] = 0;
  options[METIS_OPTION_OBJTYPE] = METIS_OBJTYPE_CUT;
  options[METIS_OPTION_SEED] = settings.seed;
  options[METIS_OPTION_NITER] = settings.refinement_iterations;
  options[METIS_OPTION_NCUTS] = settings.number_of_cuts;

    if(settings.connect_graph)
    {
        options[METIS_OPTION_CONTIG] = 1;
    }
    else
    {
        options[METIS_OPTION_CONTIG] = 0;
    }


  if (!std::isfinite(settings.imbalance_tolerance) ||
      settings.imbalance_tolerance <= 1.0f) {
    throw std::invalid_argument("Imbalance tolerance must be greater than 1");
  }

  real_t imbalance = static_cast<real_t>(settings.imbalance_tolerance);

  int status;

  {
    ScopedTimer timer("METIS_PartGraphKway");

    status = METIS_PartGraphKway(&nvtxs, &ncon, graph.xadj.data(),
                                 graph.adjncy.data(), nullptr, nullptr, nullptr,
                                 &nparts, nullptr, &imbalance, options,
                                 &objective, partition.data());
  }

  if (status != METIS_OK) {
    throw std::runtime_error("METIS partitioning failed: " +
                             std::to_string(status));
  }

  // Compact partition IDs in case METIS produces empty parts.
  std::vector<int> remap(partition_count, -1);

  int actual_count = 0;

  for (int i = 0; i < face_count; ++i) {
    const idx_t cluster = partition[i];

    if (cluster < 0 || cluster >= nparts) {
      throw std::runtime_error("METIS returned an invalid partition ID");
    }

    if (remap[cluster] == -1) {
      remap[cluster] = actual_count++;
    }

    result.face_to_cluster[i] = remap[cluster];
  }

  result.cluster_count = actual_count;
  result.edge_cut = static_cast<int>(objective);

  return result;
}

}  // namespace renderer