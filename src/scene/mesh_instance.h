#ifndef RENDERER_SCENE_MESH_INSTANCE_H_
#define RENDERER_SCENE_MESH_INSTANCE_H_

#include <cstdint>
#include <string>

#include "assets/asset_id.h"
#include "scene/transform.h"

namespace renderer {

using InstanceId = std::uint64_t;

inline constexpr InstanceId kInvalidInstanceId = 0;

struct MeshInstance {
  InstanceId id = kInvalidInstanceId;
  AssetId asset_id = kInvalidAssetId;

  std::string name = "Mesh";

  Transform transform;

  bool visible = true;
};

}  // namespace renderer

#endif  // RENDERER_SCENE_MESH_INSTANCE_H_