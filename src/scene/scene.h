
#ifndef RENDERER_SCENE_SCENE_H_
#define RENDERER_SCENE_SCENE_H_

#include <string>
#include <vector>

#include "geometry/bounding_box.h"
#include "scene/lighting.h"
#include "scene/mesh_instance.h"

namespace renderer {
class AssetManager;
class Scene {
 public:
  Scene() = default;

  InstanceId AddMesh(AssetId asset_id, const std::string& name = "Mesh",
                     const Transform& transform = Transform{});

  bool RemoveMesh(InstanceId id);
  BoundingBox GetInstanceBounds(InstanceId id,
                                const AssetManager& assets) const;

  BoundingBox GetBounds(const AssetManager& assets) const;
  InstanceId DuplicateMesh(InstanceId id);

  MeshInstance* GetInstance(InstanceId id);
  const MeshInstance* GetInstance(InstanceId id) const;

  const std::vector<MeshInstance>& instances() const { return instances_; }

  Lighting& lighting() { return lighting_; }

  const Lighting& lighting() const { return lighting_; }

  void Clear();

 private:
  InstanceId next_id_ = 1;

  std::vector<MeshInstance> instances_;
  Lighting lighting_;
};

}  // namespace renderer

#endif  // RENDERER_SCENE_SCENE_H_
