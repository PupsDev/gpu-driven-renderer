#include "assets/asset_manager.h"

#include <stdexcept>
#include <utility>

#include "assets/mesh_loader.h"
#include "core/profilling/scoped_timer.h"
#include "processing/clustering/cluster_builder.h"

namespace renderer {

void AssetManager::InitializeGeometryPool() {
  if (geometry_pool_) {
    return;
  }

  constexpr std::size_t kMiB = 1024 * 1024;

  geometry_pool_ =
      std::make_unique<GeometryPool>(256 * kMiB,   // Vertex buffer.
                                     1024 * kMiB,  // Index buffer.
                                     32 * kMiB);   // Cluster metadata buffer.
}
void AssetManager::BuildPooledGeometry(AssetId id) {
  MeshAsset& asset = GetMesh(id);

  InitializeGeometryPool();

  // Upload conventional geometry.
  if (!HasPooledGeometry(id)) {
    asset.geometry_handle = geometry_pool_->Upload(asset.mesh);
  }

  // Upload clustered geometry.
  if (asset.clustered) {
    const auto& allocation =
        geometry_pool_->GetAllocation(asset.geometry_handle);

    if (!allocation.HasClusters()) {
      geometry_pool_->UploadClusters(asset.geometry_handle,
                                     asset.clustered->mesh);
    }
  }
}
bool AssetManager::HasPooledGeometry(AssetId id) const {
  if (!geometry_pool_ || !HasMesh(id)) {
    return false;
  }

  const MeshAsset& asset = GetMesh(id);

  return asset.geometry_handle != kInvalidGeometryHandle &&
         geometry_pool_->Contains(asset.geometry_handle);
}
void AssetManager::ReleasePooledGeometry(AssetId id) {
  MeshAsset& asset = GetMesh(id);

  if (HasPooledGeometry(id)) {
    geometry_pool_->Release(asset.geometry_handle);
  }

  asset.geometry_handle = kInvalidGeometryHandle;
}
void AssetManager::CollectGarbage() {
  if (geometry_pool_) {
    geometry_pool_->CollectGarbage();
  }
}
bool AssetManager::HasGeometryPool() const { return geometry_pool_ != nullptr; }

GeometryPool& AssetManager::GetGeometryPool() {
  if (!geometry_pool_) {
    throw std::logic_error("Geometry pool is not initialized");
  }

  return *geometry_pool_;
}

const GeometryPool& AssetManager::GetGeometryPool() const {
  if (!geometry_pool_) {
    throw std::logic_error("Geometry pool is not initialized");
  }

  return *geometry_pool_;
}
std::vector<AssetId> AssetManager::ImportObj(
    const std::filesystem::path& path, const ObjReaderSettings& settings) {
  ScopedTimer total_timer("ImportObj");

  const auto canonical_path = std::filesystem::canonical(path);

  ObjImportResult result;

  // Read and parse the OBJ file.
  {
    ScopedTimer timer("OBJ parsing");

    result = ObjReader::Read(canonical_path, settings);
  }

  std::vector<AssetId> ids;
  ids.reserve(result.objects.size());

  // Register mesh assets and upload GPU resources.
  {
    ScopedTimer timer("Asset registration");

    for (ObjObject& object : result.objects) {
      const AssetId id =
          RegisterMesh(std::move(object.mesh), object.name, canonical_path);

      ids.push_back(id);
    }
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
  ScopedTimer total_timer("BuildClusters");

  MeshAsset& asset = GetMesh(id);

  if (asset.mesh.adjacency.dual_graph.size() !=
      static_cast<std::size_t>(asset.mesh.geometry.nFaces)) {
    ScopedTimer timer("Build adjacency");
    asset.mesh.BuildAdjacency();
  }

  PartitionResult partition;

  {
    ScopedTimer timer("METIS partitioning");

    partition = MeshPartitioner::Partition(asset.mesh, settings);
  }

  ClusteredMesh clustered_mesh;

  {
    ScopedTimer timer("Cluster construction");

    clustered_mesh = ClusterBuilder::Build(asset.mesh, partition);
  }

  std::unique_ptr<ClusteredRepresentation> representation;

  {
    ScopedTimer timer("Clustered GPU upload");

    representation = std::make_unique<ClusteredRepresentation>(
        asset.mesh, std::move(clustered_mesh));
  }

  ReleasePooledGeometry(id);

  asset.clustered = std::move(representation);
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