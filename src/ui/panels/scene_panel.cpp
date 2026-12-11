#include "ui/panels/scene_panel.h"

#include <imgui.h>

#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <string>

#include "assets/asset_manager.h"
#include "scene/scene.h"
#include "ui/widgets/fixed_panel.h"
namespace renderer {

void ScenePanel::DrawMeshCopyPanel() {
  if (!show_mesh_copy_panel_) {
    return;
  }

  if (ImGui::Begin(
          "Generate Mesh Copies",
          &show_mesh_copy_panel_)) {

    ImGui::SliderInt(
        "Copies",
        &mesh_copy_settings_.count,
        1, 1000);

    ImGui::DragFloat(
        "Spatial extent",
        &mesh_copy_settings_.extent,
        1.0f, 0.0f, 10000.0f);

    ImGui::Checkbox(
        "Random rotations",
        &mesh_copy_settings_.random_rotation);

    ImGui::InputScalar(
        "Seed",
        ImGuiDataType_U32,
        &mesh_copy_settings_.seed);

    ImGui::Separator();

    if (ImGui::Button("Generate copies")) {
      if (on_generate_copies_) {
        std::cout << "Calling GenerateMeshCopies\n";
        on_generate_copies_(mesh_copy_settings_);
      } else {
        std::cout << "ERROR: Callback is empty\n";
      }
    }
          }

  ImGui::End();
}
void ScenePanel::Draw(
    Scene& scene,
    const AssetManager& assets,
    const PanelRect& rect) {
  if (BeginFixedPanel("Scene", rect)) {

    ImGui::Text("Objects: %zu", scene.instances().size());

    if (ImGui::Button("Generate mesh copies...")) {
      show_mesh_copy_panel_ = true;
    }

    ImGui::Separator();

    DrawInstanceList(scene);

    ImGui::Separator();

    DrawInspector(scene, assets);
  }

  ImGui::End();

  // Independent window.
  DrawMeshCopyPanel();
}

void ScenePanel::DrawInstanceList(Scene& scene) {
  for (const MeshInstance& instance : scene.instances()) {
    const std::string id = std::to_string(instance.id);

    ImGui::PushID(id.c_str());

    bool selected = selected_id_ == instance.id;

    if (!instance.visible) {
      ImGui::PushStyleVar(
          ImGuiStyleVar_Alpha,
          ImGui::GetStyle().Alpha * 0.5f);
    }

    if (ImGui::Selectable(instance.name.c_str(), selected)) {
      selected_id_ = instance.id;
    }

    if (!instance.visible) {
      ImGui::PopStyleVar();
    }

    ImGui::PopID();
  }
}

void ScenePanel::DrawInspector(
    Scene& scene,
    const AssetManager& assets) {
  MeshInstance* instance = scene.GetInstance(selected_id_);

  if (!instance) {
    selected_id_ = kInvalidInstanceId;

    ImGui::TextDisabled("No object selected");
    return;
  }

  const std::string id = std::to_string(instance->id);

  ImGui::PushID(id.c_str());

  ImGui::TextUnformatted(instance->name.c_str());

  ImGui::Checkbox("Visible", &instance->visible);

  // Transformation.
  if (ImGui::CollapsingHeader(
          "Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
    Transform& transform = instance->transform;

    ImGui::DragFloat3(
        "Position",
        glm::value_ptr(transform.position),
        0.01f);

    ImGui::DragFloat3(
        "Rotation",
        glm::value_ptr(transform.rotation),
        0.5f);

    ImGui::DragFloat3(
        "Scale",
        glm::value_ptr(transform.scale),
        0.01f, 0.001f, 1000.0f);

    if (ImGui::Button("Reset transform")) {
      transform.Reset();
    }
  }

  // Geometry information.
  if (ImGui::CollapsingHeader(
          "Geometry", ImGuiTreeNodeFlags_DefaultOpen)) {
    if (assets.HasMesh(instance->asset_id)) {
      const MeshAsset& asset =
          assets.GetMesh(instance->asset_id);

      const Geometry& geometry = asset.mesh.geometry;

      ImGui::Text("Asset: %s", asset.name.c_str());

      ImGui::Text("Vertices: %d",
                  geometry.nVertices);

      ImGui::Text("Triangles: %d",
                  geometry.nFaces);

      ImGui::TextWrapped(
          "Path: %s", asset.path.string().c_str());
    } else {
      ImGui::TextDisabled("Missing asset");
    }
  }

  ImGui::Separator();

  const bool duplicate = ImGui::Button("Duplicate");

  ImGui::SameLine();

  const bool remove = ImGui::Button("Delete");

  ImGui::PopID();

  // Perform mutations only after using the instance pointer.
  if (remove) {
    scene.RemoveMesh(selected_id_);
    selected_id_ = kInvalidInstanceId;
  } else if (duplicate) {
    selected_id_ = scene.DuplicateMesh(selected_id_);
  }
}

}  // namespace renderer