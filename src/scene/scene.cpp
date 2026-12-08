#include "scene/scene.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "assets/asset_manager.h"

namespace renderer {

BoundingBox Scene::GetInstanceBounds(InstanceId id,
                                     const AssetManager& assets) const {
  const MeshInstance* instance = GetInstance(id);

  if (!instance || !assets.HasMesh(instance->asset_id)) {
    return {};
  }

  const MeshAsset& asset = assets.GetMesh(instance->asset_id);

  return asset.bounds.Transformed(instance->transform.GetMatrix());
}

BoundingBox Scene::GetBounds(const AssetManager& assets) const {
  BoundingBox bounds;

  for (const MeshInstance& instance : instances_) {
    if (!instance.visible || !assets.HasMesh(instance.asset_id)) {
      continue;
    }

    const MeshAsset& asset = assets.GetMesh(instance.asset_id);

    bounds.Expand(asset.bounds.Transformed(instance.transform.GetMatrix()));
  }

  return bounds;
}

InstanceId Scene::AddMesh(AssetId asset_id, const std::string& name,
                          const Transform& transform) {
  if (asset_id == kInvalidAssetId) {
    throw std::invalid_argument("Invalid asset ID");
  }

  MeshInstance instance;

  instance.id = next_id_++;
  instance.asset_id = asset_id;
  instance.name = name;
  instance.transform = transform;

  const InstanceId id = instance.id;

  instances_.push_back(std::move(instance));

  return id;
}

bool Scene::RemoveMesh(InstanceId id) {
  return std::erase_if(instances_, [id](const MeshInstance& instance) {
           return instance.id == id;
         }) != 0;
}

MeshInstance* Scene::GetInstance(InstanceId id) {
  auto it = std::find_if(
      instances_.begin(), instances_.end(),
      [id](const MeshInstance& instance) { return instance.id == id; });

  return it != instances_.end() ? &*it : nullptr;
}

const MeshInstance* Scene::GetInstance(InstanceId id) const {
  auto it = std::find_if(
      instances_.begin(), instances_.end(),
      [id](const MeshInstance& instance) { return instance.id == id; });

  return it != instances_.end() ? &*it : nullptr;
}

InstanceId Scene::DuplicateMesh(InstanceId id) {
  const MeshInstance* source = GetInstance(id);

  if (!source) {
    return kInvalidInstanceId;
  }

  MeshInstance duplicate = *source;

  duplicate.id = next_id_++;
  duplicate.name += " Copy";

  const InstanceId duplicate_id = duplicate.id;

  instances_.push_back(std::move(duplicate));

  return duplicate_id;
}

void Scene::Clear() { instances_.clear(); }

}  // namespace renderer