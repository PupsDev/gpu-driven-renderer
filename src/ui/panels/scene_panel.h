#ifndef RENDERER_UI_PANELS_SCENE_PANEL_H_
#define RENDERER_UI_PANELS_SCENE_PANEL_H_

#include "scene/mesh_instance.h"

namespace renderer {

class Scene;
class AssetManager;

class ScenePanel {
public:
  void Draw(Scene& scene, const AssetManager& assets);

  InstanceId selected_id() const {
    return selected_id_;
  }

  void Select(InstanceId id) {
    selected_id_ = id;
  }

private:
  void DrawInstanceList(Scene& scene);

  void DrawInspector(
      Scene& scene,
      const AssetManager& assets);

  InstanceId selected_id_ = kInvalidInstanceId;
};

}  // namespace renderer

#endif  // RENDERER_UI_PANELS_SCENE_PANEL_H_