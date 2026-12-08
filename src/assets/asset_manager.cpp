#include "assets/asset_manager.h"

#include <stdexcept>
#include <utility>

#include "assets/mesh_loader.h"
#include "processing/clustering/cluster_builder.h"

namespace renderer {
std::vector<AssetId> AssetManager::ImportObj(
    const std::filesystem::path& path, const ObjReaderSettings& settings) {
  const auto canonical_path = std::filesystem::canonical(path);

  ObjImportResult result = ObjReader::Read(canonical_path, settings);

  std::vector<AssetId> ids;
  ids.reserve(result.objects.size());

  for (ObjObject& object : result.objects) {
    const AssetId id =
        RegisterMesh(std::move(object.mesh), object.name, canonical_path);

    ids.push_back(id);
  }

  return ids;
}
AssetId AssetManager::RegisterMesh(Mesh mesh, const std::string& name,
                                   const std::filesystem::path& path) {
  auto asset = std::make_unique<MeshAsset>();

  asset->id = next_id_++;
  asset->name = name;
  asset->path = path;

  asset->mesh = std::move(mesh);

  asset->bounds = BoundingBox::FromPoints(asset->mesh.geometry.positions);

  asset->gpu_mesh = std::make_unique<GpuMesh>(asset->mesh);

  const AssetId id = asset->id;

  meshes_.emplace(id, std::move(asset));

  return id;
}
AssetId AssetManager::LoadMesh(const std::filesystem::path& path) {
  const auto canonical_path = std::filesystem::canonical(path);

  // Check existing asset cache.
  if (const auto it = path_to_id_.find(canonical_path);
      it != path_to_id_.end()) {
    return it->second;
  }

  ObjReaderSettings settings;
  settings.mode = ObjImportMode::kMerged;
  settings.preallocate = true;

  ObjImportResult result = ObjReader::Read(canonical_path, settings);

  ObjObject& object = result.objects.front();

  const AssetId id =
      RegisterMesh(std::move(object.mesh), object.name, canonical_path);

  path_to_id_.emplace(canonical_path, id);

  return id;
}
void AssetManager::BuildClusters(AssetId id,
                                 const PartitionSettings& settings) {
  MeshAsset& asset = GetMesh(id);

  // Build topology if necessary.
  if (asset.mesh.adjacency.dual_graph.size() !=
      static_cast<std::size_t>(asset.mesh.geometry.nFaces)) {
    asset.mesh.BuildAdjacency();
  }

  // Partition.
  const PartitionResult partition =
      MeshPartitioner::Partition(asset.mesh, settings);

  // Build clustered geometry.
  ClusteredMesh clustered_mesh = ClusterBuilder::Build(asset.mesh, partition);

  // Upload and replace the old representation.
  asset.clustered = std::make_unique<ClusteredRepresentation>(
      asset.mesh, std::move(clustered_mesh));
}

bool AssetManager::HasClusters(AssetId id) const {
  const auto it = meshes_.find(id);

  return it != meshes_.end() && it->second->clustered != nullptr;
}

void AssetManager::RemoveClusters(AssetId id) { GetMesh(id).clustered.reset(); }

MeshAsset& AssetManager::GetMesh(AssetId id) { return *meshes_.at(id); }

const MeshAsset& AssetManager::GetMesh(AssetId id) const {
  return *meshes_.at(id);
}

bool AssetManager::HasMesh(AssetId id) const { return meshes_.contains(id); }

void AssetManager::Clear() {
  path_to_id_.clear();
  meshes_.clear();
}

}  // namespace renderer