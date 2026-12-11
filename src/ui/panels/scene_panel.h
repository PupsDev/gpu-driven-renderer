#ifndef RENDERER_UI_PANELS_SCENE_PANEL_H_
#define RENDERER_UI_PANELS_SCENE_PANEL_H_

#include <core/mesh_copy_settings.h>
#include <ui/panel_layout.h>

#include <functional>

#include "scene/mesh_instance.h"

namespace renderer {

class Scene;
class AssetManager;

class ScenePanel {
public:
  void Draw(
      Scene& scene,
      const AssetManager& assets,
      const PanelRect& rect);

  InstanceId selected_id() const {
    return selected_id_;
  }

  void Select(InstanceId id) {
    selected_id_ = id;
  }
  void SetGenerateCopiesCallback(
      std::function<void(const MeshCopySettings&)> callback) {
    on_generate_copies_ = std::move(callback);
  }

private:
  void DrawInstanceList(Scene& scene);
  void DrawMeshCopyPanel();

  void DrawInspector(
      Scene& scene,
      const AssetManager& assets);

  std::function<void(const MeshCopySettings&)>
    on_generate_copies_;
  MeshCopySettings mesh_copy_settings_;
  bool show_mesh_copy_panel_ = false;
  InstanceId selected_id_ = kInvalidInstanceId;
};

}  // namespace renderer

#endif  // RENDERER_UI_PANELS_SCENE_PANEL_H_