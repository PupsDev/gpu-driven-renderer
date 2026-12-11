#ifndef RENDERER_ASSETS_ASSET_MANAGER_H_
#define RENDERER_ASSETS_ASSET_MANAGER_H_

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "assets/asset_id.h"
#include "assets/mesh_asset.h"
#include "assets/readers/obj_reader.h"
#include "processing/partitioning/mesh_partitioner.h"
#include "rendering/geometry/geometry_pool.h"
#include "io/cluster_io.h"
#include "geometry/payload/geometry_store.h"
namespace renderer {

class AssetManager {
 public:
  AssetManager() = default;
  AssetId DuplicateMesh(
     AssetId source_id,
     const std::string& name);

  std::vector<AssetId> Import(
      const std::filesystem::path& path,
      const ObjReaderSettings& settings = {});

  // Mesh management.
  AssetId LoadMesh(const std::filesystem::path& path);
  void BuildClusters(AssetId id, const PartitionSettings& settings = {});
  void UploadClusters(AssetId id, ClusteredMesh clustered_mesh);
  ClusteredMesh PrepareClusters(Mesh& mesh,
                                const PartitionSettings& clustered_mesh);
  void BuildClustersParallel(std::span<const AssetId> ids,
                             const PartitionSettings& settings,
                             unsigned int worker_count = 0);
  std::vector<AssetId> ImportObj(const std::filesystem::path& path,
                                 const ObjReaderSettings& settings = {});

  void BuildGeometryPayloads(AssetId id);

  void RemoveGeometryPayloads(AssetId id);

  GeometryStore& GetGeometryStore() {
    return geometry_store_;
  }

  const GeometryStore& GetGeometryStore() const {
    return geometry_store_;
  }
  std::vector<AssetId> ImportClusters(
    const std::filesystem::path& path);

  bool ExportClusters(
      const std::filesystem::path& path,
      const std::vector<AssetId>& ids) const;

  MeshAsset& GetMesh(AssetId id);
  const MeshAsset& GetMesh(AssetId id) const;

  bool HasMesh(AssetId id) const;

  // Clustered representations.

  bool HasClusters(AssetId id) const;

  void RemoveClusters(AssetId id);

  // Pooled geometry.
  void InitializeGeometryPool();

  void BuildPooledGeometry(AssetId id);

  void ReleasePooledGeometry(AssetId id);

  [[nodiscard]] bool HasGeometryPool() const;

  [[nodiscard]] bool HasPooledGeometry(AssetId id) const;

  GeometryPool& GetGeometryPool();

  const GeometryPool& GetGeometryPool() const;

  void TestGeometryPayloads(AssetId id) const;
  // Resource management.
  void CollectGarbage();

  void Clear();

 private:
  AssetId RegisterMesh(Mesh mesh, const std::string& name,
                       const std::filesystem::path& path);

  AssetId next_id_ = 1;

  // Shared GPU geometry storage.
  std::unique_ptr<GeometryPool> geometry_pool_;

  // Registered mesh assets.
  std::unordered_map<AssetId, std::unique_ptr<MeshAsset>> meshes_;

  std::unordered_map<std::filesystem::path, AssetId> path_to_id_;

  GeometryStore geometry_store_;
};

}  // namespace renderer

#endif  // RENDERER_ASSETS_ASSET_MANAGER_H_