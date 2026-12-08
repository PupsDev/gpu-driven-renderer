#ifndef RENDERER_ASSETS_ASSET_MANAGER_H_
#define RENDERER_ASSETS_ASSET_MANAGER_H_

#include <filesystem>
#include <memory>
#include <unordered_map>

#include "assets/asset_id.h"
#include "assets/mesh_asset.h"
#include "assets/readers/obj_reader.h"
#include "processing/partitioning/mesh_partitioner.h"
namespace renderer {

class AssetManager {
 public:
  AssetManager() = default;

  AssetId LoadMesh(const std::filesystem::path& path);

  std::vector<AssetId> ImportObj(const std::filesystem::path& path,
                                 const ObjReaderSettings& settings = {});

  MeshAsset& GetMesh(AssetId id);
  const MeshAsset& GetMesh(AssetId id) const;

  bool HasMesh(AssetId id) const;

  void BuildClusters(AssetId id, const PartitionSettings& settings = {});

  bool HasClusters(AssetId id) const;

  void RemoveClusters(AssetId id);

  void Clear();

 private:
  AssetId RegisterMesh(Mesh mesh, const std::string& name,
                       const std::filesystem::path& path);
  AssetId next_id_ = 1;

  std::unordered_map<AssetId, std::unique_ptr<MeshAsset>> meshes_;

  std::unordered_map<std::filesystem::path, AssetId> path_to_id_;
};

}  // namespace renderer

#endif