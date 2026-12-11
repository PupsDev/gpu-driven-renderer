#include "assets/asset_manager.h"

#include <stdexcept>
#include <utility>
#include "geometry/payload/geometry_payload_builder.h"
#include "assets/mesh_loader.h"
#include "core/profilling/scoped_timer.h"
#include "processing/clustering/cluster_builder.h"
#include "geometry/payload/geometry_payload_builder.h"
namespace renderer {

void AssetManager::InitializeGeometryPool() {
  if (geometry_pool_) {
    return;
  }

  constexpr std::size_t kMiB = 1024 * 1024;

  geometry_pool_ =
      std::make_unique<GeometryPool>((1024+512) * kMiB,   // Vertex buffer.
                                     (1024+1024+512) * kMiB,  // Index buffer.
                                     32 * kMiB);   // Cluster metadata buffer.
}
void AssetManager::BuildGeometryPayloads(AssetId id) {
  MeshAsset& asset = GetMesh(id);

  if (!asset.clustered) {
    throw std::runtime_error(
        "Clustered representation has not been built");
  }

  if (!asset.cluster_payload_ids.empty()) {
    return;
  }

  ScopedTimer timer("Build geometry payloads");

  auto payloads =
      GeometryPayloadBuilder::FromClusters(
          asset.mesh,
          asset.clustered->mesh);

  asset.cluster_payload_ids =
      geometry_store_.RegisterBatch(
          std::move(payloads));
}
void AssetManager::RemoveGeometryPayloads(AssetId id) {
  MeshAsset& asset = GetMesh(id);

  for (GeometryId geometry_id :
       asset.cluster_payload_ids) {
    geometry_store_.Remove(geometry_id);
       }

  asset.cluster_payload_ids.clear();
}
void AssetManager::TestGeometryPayloads(
    AssetId id) const {
  const MeshAsset& asset = GetMesh(id);

  if (!asset.clustered) {
    throw std::runtime_error(
        "Clustered representation has not been built");
  }

  std::vector<GeometryPayload> payloads;

  {
    ScopedTimer timer("Build geometry payloads");

    payloads = GeometryPayloadBuilder::FromClusters(
        asset.mesh,
        asset.clustered->mesh);
  }

  std::size_t total_vertices = 0;
  std::size_t total_triangles = 0;
  std::size_t total_bytes = 0;
  std::size_t allocated_bytes = 0;

  for (const GeometryPayload& payload : payloads) {
    total_vertices += payload.vertex_count();
    total_triangles += payload.triangle_count();
    total_bytes += payload.size_bytes();

    allocated_bytes +=
        payload.positions.capacity() * sizeof(glm::vec3) +
        payload.indices.capacity() * sizeof(std::uint32_t);
  }

  const std::size_t original_vertices =
      asset.mesh.geometry.positions.size();

  const std::size_t original_bytes =
      original_vertices * sizeof(glm::vec3) +
      asset.mesh.geometry.faces.size() *
          sizeof(std::uint32_t);

  const double duplication_ratio =
      original_vertices > 0
          ? static_cast<double>(total_vertices) /
                original_vertices
          : 0.0;

  const double memory_overhead =
      original_bytes > 0
          ? 100.0 *
                (static_cast<double>(total_bytes) /
                     original_bytes -
                 1.0)
          : 0.0;

  constexpr double kMiB = 1024.0 * 1024.0;

  std::cout
      << "\n--- Geometry payload statistics ---\n"
      << "Asset: " << asset.name << '\n'
      << "Payloads: " << payloads.size() << '\n'
      << "Original vertices: " << original_vertices << '\n'
      << "Payload vertices: " << total_vertices << '\n'
      << "Vertex duplication ratio: "
      << duplication_ratio << '\n'
      << "Triangles: " << total_triangles << '\n'
      << "Original geometry: "
      << original_bytes / kMiB << " MiB\n"
      << "Payload geometry: "
      << total_bytes / kMiB << " MiB\n"
      << "Allocated payload memory: "
      << allocated_bytes / kMiB << " MiB\n"
      << "Memory overhead: "
      << memory_overhead << "%\n"
      << "-----------------------------------\n";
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


bool AssetManager::ExportClusters(
    const std::filesystem::path& path,
    const std::vector<AssetId>& ids) const
{
    ClusterFile file;

    constexpr uint32_t max_local_vertices = 65536;
    constexpr uint32_t invalid_material =
        std::numeric_limits<uint32_t>::max();

    for (AssetId id : ids) {

        if (!HasMesh(id) || !HasClusters(id))
            return false;

        const MeshAsset& asset = GetMesh(id);

        const auto& geometry = asset.mesh.geometry;
        const auto& clustered = asset.clustered->mesh;

        // Object descriptor.
        ObjectDescriptor object{};

        object.name_offset =
            static_cast<uint32_t>(file.strings.size());

        object.first_cluster =
            static_cast<uint32_t>(file.clusters.size());

        object.cluster_count =
            static_cast<uint32_t>(clustered.clusters.size());

        object.material_id = invalid_material;

        // Store object name.
        file.strings.insert(
            file.strings.end(),
            asset.name.begin(),
            asset.name.end());

        file.strings.push_back('\0');

        // Object bounding box.
        for (int i = 0; i < 3; ++i) {
            object.bbox_min[i] = asset.bounds.min()[i];
            object.bbox_max[i] = asset.bounds.max()[i];
        }

        // Allocate remapping buffers once per object.
        std::vector<int32_t> remap(
            geometry.positions.size(), -1);

        std::vector<uint32_t> touched;
        touched.reserve(max_local_vertices);

        // Reserve index storage.
        file.indices.reserve(
            file.indices.size() + clustered.indices.size());

        // Export individual clusters.
        for (const auto& cluster : clustered.clusters) {

            ClusterDescriptor descriptor{};

            descriptor.first_vertex =
                static_cast<uint32_t>(
                    file.positions.size() / 3);

            descriptor.first_index =
                static_cast<uint32_t>(
                    file.indices.size());

            descriptor.index_count = cluster.index_count;

            touched.clear();

            // Build cluster-local geometry.
            for (uint32_t i = 0;
                 i < cluster.index_count; ++i)
            {
                const uint32_t global_index =
                    clustered.indices[
                        cluster.first_index + i];

                int32_t& local_index = remap[global_index];

                // First occurrence of this vertex.
                if (local_index == -1) {

                    if (touched.size() >= max_local_vertices)
                        return false;

                    local_index =
                        static_cast<int32_t>(touched.size());

                    touched.push_back(global_index);

                    const auto& p =
                        geometry.positions[global_index];

                    file.positions.push_back(p.x);
                    file.positions.push_back(p.y);
                    file.positions.push_back(p.z);
                }

                file.indices.push_back(
                    static_cast<uint16_t>(local_index));
            }

            descriptor.vertex_count =
                static_cast<uint32_t>(touched.size());

            // Reset only the visited vertices.
            for (uint32_t index : touched)
                remap[index] = -1;

            // Cluster bounding sphere.
            const glm::vec3 center =
                (cluster.bounds.min() +
                 cluster.bounds.max()) * 0.5f;

            descriptor.center[0] = center.x;
            descriptor.center[1] = center.y;
            descriptor.center[2] = center.z;

            descriptor.radius = glm::length(
                cluster.bounds.max() - center);

            file.clusters.push_back(descriptor);
        }

        file.objects.push_back(object);
    }

    return cluster_io::Write(path, file);
}

std::vector<AssetId> AssetManager::Import(
    const std::filesystem::path& path,
    const ObjReaderSettings& settings)
{
  auto extension = path.extension().string();

  std::transform(
      extension.begin(),
      extension.end(),
      extension.begin(),
      [](unsigned char c) {
          return std::tolower(c);
      });

  if (extension == ".obj") {
    return ImportObj(path, settings);
  }

  if (extension == ".clusters") {
    return ImportClusters(path);
  }

  std::cerr << "Unsupported file format: "
            << extension << '\n';

  return {};
}
std::vector<AssetId> AssetManager::ImportClusters(
    const std::filesystem::path& path)
{
    ClusterFile file;

    if (!cluster_io::Read(path, file))
        return {};

    std::vector<AssetId> ids;
    ids.reserve(file.objects.size());

    for (const auto& object : file.objects) {

        const std::string name(
            file.strings.data() + object.name_offset);

        Mesh mesh;
        ClusteredMesh clustered;

        auto& geometry = mesh.geometry;

        clustered.clusters.reserve(object.cluster_count);

        // Reconstruct individual clusters.
        for (uint32_t c = 0; c < object.cluster_count; ++c) {

            const auto& descriptor =
                file.clusters[object.first_cluster + c];

            Cluster cluster{};

            const uint32_t vertex_offset =
                static_cast<uint32_t>(
                    geometry.positions.size());

            cluster.first_index =
                static_cast<uint32_t>(
                    clustered.indices.size());

            cluster.index_count = descriptor.index_count;

            // Restore vertex positions.
            for (uint32_t v = 0;
                 v < descriptor.vertex_count; ++v)
            {
                const size_t offset =
                    (size_t(descriptor.first_vertex) + v) * 3;

                geometry.positions.emplace_back(
                    file.positions[offset],
                    file.positions[offset + 1],
                    file.positions[offset + 2]);
            }

          // Restore object-local indices and faces.
          for (uint32_t i = 0; i < descriptor.index_count; ++i) {
            const uint32_t local_index =
                file.indices[descriptor.first_index + i];

            const uint32_t index = vertex_offset + local_index;

            clustered.indices.push_back(index);
            geometry.faces.push_back(static_cast<int>(index));
          }


          // Restore face-to-cluster mapping.
          clustered.face_to_cluster.insert(
              clustered.face_to_cluster.end(),
              descriptor.index_count / 3,
              c);

            // Compute cluster bounding box.
            std::vector<glm::vec3> cluster_positions(
                geometry.positions.begin() + vertex_offset,
                geometry.positions.end());

            cluster.bounds =
                BoundingBox::FromPoints(cluster_positions);
            cluster.sphere = BoundingSphere(
                glm::vec3(
                    descriptor.center[0],
                    descriptor.center[1],
                    descriptor.center[2]),
                descriptor.radius);
            clustered.clusters.push_back(cluster);
        }
      geometry.nVertices =
       static_cast<int>(geometry.positions.size());

      geometry.nFaces =
          static_cast<int>(geometry.faces.size() / 3);
      // Register the mesh.
      const AssetId id = RegisterMesh(
          std::move(mesh), name, path);

      // Initialize the clustered representation.
      UploadClusters(id, std::move(clustered));

      ids.push_back(id);
    }

    return ids;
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
ClusteredMesh AssetManager::PrepareClusters(Mesh& mesh,
                                            const PartitionSettings& settings) {
  if (mesh.adjacency.dual_graph.size() !=
      static_cast<std::size_t>(mesh.geometry.nFaces)) {
    mesh.adjacency.BuildDualGraph(mesh.geometry);
  }

  PartitionResult partition = MeshPartitioner::Partition(mesh, settings);

  return ClusterBuilder::Build(mesh, partition);
}
void AssetManager::BuildClustersParallel(std::span<const AssetId> ids,
                                         const PartitionSettings& settings,
                                         unsigned int worker_count) {
  ScopedTimer total_timer("BuildClustersParallel");

  if (ids.empty()) {
    return;
  }

  // ----------------------------------------------------------
  // Prepare independent processing jobs.
  // ----------------------------------------------------------

  struct Job {
    AssetId id;
    MeshAsset* asset;

    ClusteredMesh result;
    std::exception_ptr error;
  };

  std::vector<Job> jobs;
  jobs.reserve(ids.size());

  std::unordered_set<AssetId> processed_ids;
  processed_ids.reserve(ids.size());

  for (AssetId id : ids) {
    // Multiple instances may reference the same asset.
    if (!processed_ids.insert(id).second) {
      continue;
    }

    jobs.push_back({id, &GetMesh(id), {}, {}});
  }

  // ----------------------------------------------------------
  // Determine worker count.
  // ----------------------------------------------------------

  if (worker_count == 0) {
    worker_count = std::max(1u, std::thread::hardware_concurrency() / 2);
  }

  worker_count = static_cast<unsigned int>(
      std::min<std::size_t>(worker_count, jobs.size()));

  std::atomic<std::size_t> next_job{0};

  // ----------------------------------------------------------
  // Parallel CPU preprocessing.
  // ----------------------------------------------------------

  {
    ScopedTimer timer("Parallel CPU preprocessing");

    std::vector<std::jthread> workers;
    workers.reserve(worker_count);

    for (unsigned int i = 0; i < worker_count; ++i) {
      workers.emplace_back([&]() {
        while (true) {
          const std::size_t index =
              next_job.fetch_add(1, std::memory_order_relaxed);

          if (index >= jobs.size()) {
            break;
          }

          Job& job = jobs[index];

          try {
            job.result = PrepareClusters(job.asset->mesh, settings);

          } catch (...) {
            job.error = std::current_exception();
          }
        }
      });
    }

    // std::jthread destructors join all workers.
  }

  // ----------------------------------------------------------
  // Check preprocessing errors.
  // ----------------------------------------------------------

  for (const Job& job : jobs) {
    if (job.error) {
      std::rethrow_exception(job.error);
    }
  }

  // ----------------------------------------------------------
  // Sequential GPU uploads on the rendering thread.
  // ----------------------------------------------------------

  {
    ScopedTimer timer("Batch GPU upload");

    for (Job& job : jobs) {
      UploadClusters(job.id, std::move(job.result));
    }
  }
}
void AssetManager::UploadClusters(AssetId id, ClusteredMesh clustered_mesh) {
  MeshAsset& asset = GetMesh(id);

  auto representation = std::make_unique<ClusteredRepresentation>(
      asset.mesh, std::move(clustered_mesh));

  RemoveGeometryPayloads(id);
  ReleasePooledGeometry(id);

  asset.clustered = std::move(representation);
}
void AssetManager::BuildClusters(AssetId id,
                                 const PartitionSettings& settings) {
  MeshAsset& asset = GetMesh(id);

  ClusteredMesh clustered_mesh = PrepareClusters(asset.mesh, settings);

  UploadClusters(id, std::move(clustered_mesh));
}

bool AssetManager::HasClusters(AssetId id) const {
  const auto it = meshes_.find(id);

  return it != meshes_.end() && it->second->clustered != nullptr;
}

void AssetManager::RemoveClusters(AssetId id) {
  ReleasePooledGeometry(id);
  RemoveGeometryPayloads(id);
  GetMesh(id).clustered.reset();
}

MeshAsset& AssetManager::GetMesh(AssetId id) { return *meshes_.at(id); }

const MeshAsset& AssetManager::GetMesh(AssetId id) const {
  return *meshes_.at(id);
}

bool AssetManager::HasMesh(AssetId id) const { return meshes_.contains(id); }
AssetId AssetManager::DuplicateMesh(
    AssetId source_id,
    const std::string& name) {
  const MeshAsset& source = GetMesh(source_id);

  // Deep copy CPU geometry.
  Mesh mesh = source.mesh;

  // Register independent asset and GPU geometry.
  const AssetId id = RegisterMesh(
      std::move(mesh),
      name,
      source.path);

  // Copy the existing clustered representation.
  if (source.clustered) {
    ClusteredMesh clustered = source.clustered->mesh;

    UploadClusters(id, std::move(clustered));
  }

  return id;
}
void AssetManager::Clear() {
  path_to_id_.clear();

  meshes_.clear();

  geometry_store_.Clear();

  geometry_pool_.reset();
}

}  // namespace renderer