#ifndef RENDERER_ASSETS_MESH_ASSET_H_
#define RENDERER_ASSETS_MESH_ASSET_H_

#include <filesystem>
#include <memory>
#include <string>

#include "assets/asset_id.h"
#include "geometry/bounding_box.h"
#include "geometry/mesh.h"
#include "rendering/clustered/clustered_representation.h"
#include "rendering/conventional/gpu_mesh.h"
#include "rendering/geometry/geometry_handle.h"
#include "geometry/payload/geometry_id.h"

namespace renderer {

struct MeshAsset {
  AssetId id = kInvalidAssetId;

  std::string name;
  std::filesystem::path path;

  Mesh mesh;
  BoundingBox bounds;

  // Conventional representation.
  std::unique_ptr<GpuMesh> gpu_mesh;

  // Optional clustered representation.
  std::unique_ptr<ClusteredRepresentation> clustered;

  // Pooled GPU representation.
  GeometryHandle geometry_handle = kInvalidGeometryHandle;

  std::vector<GeometryId> cluster_payload_ids;
};

}  // namespace renderer

#endif