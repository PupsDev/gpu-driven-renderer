#include "ui/panels/renderer_panel.h"

#include <imgui.h>

#include "rendering/render_settings.h"

namespace renderer {

void DrawRendererPanel(RenderSettings& settings) {
  if (ImGui::Begin("Renderer")) {
    // Rendering mode.
    const char* modes[] = {"Conventional", "Clustered"};

    int mode = settings.mode == RenderMode::kClustered ? 1 : 0;

    if (ImGui::Combo("Rendering mode", &mode, modes, IM_ARRAYSIZE(modes))) {
      settings.mode =
          mode == 0 ? RenderMode::kConventional : RenderMode::kClustered;
    }

    ImGui::Separator();

    // General rendering settings.
    ImGui::Checkbox("Wireframe", &settings.wireframe);
    ImGui::Checkbox("Ground grid", &settings.show_grid);

    // Clustered rendering settings.
    if (settings.mode == RenderMode::kClustered &&
        ImGui::CollapsingHeader("Clustered rendering",
                                ImGuiTreeNodeFlags_DefaultOpen)) {
      auto& clustered = settings.clustered;

      // Submission strategy.
      const char* submission_modes[] = {
          "Direct", "Indirect (CPU)", "Indirect (GPU)", "Indirect Pooled (GPU)",
          "Indirect Pooled Scene (GPU)"};

      int submission_mode = static_cast<int>(clustered.submission_mode);

      if (ImGui::Combo("Submission mode", &submission_mode, submission_modes,
                       IM_ARRAYSIZE(submission_modes))) {
        clustered.submission_mode =
            static_cast<ClusterSubmissionMode>(submission_mode);
      }
      if (clustered.submission_mode == ClusterSubmissionMode::kIndirectGpu ||
          clustered.submission_mode ==
              ClusterSubmissionMode::kIndirectGpuPooled ||
          clustered.submission_mode ==
              ClusterSubmissionMode::kIndirectGpuScene) {
        ImGui::Checkbox("Collect GPU statistics",
                        &clustered.collect_gpu_statistics);
      }
      ImGui::Separator();

      // Cluster rendering.
      ImGui::Checkbox("Cluster colors", &clustered.show_cluster_colors);

      ImGui::Checkbox("Frustum culling", &clustered.frustum_culling);

      ImGui::Separator();

      // Bounding sphere visualization.
      ImGui::Checkbox("Bounding spheres", &clustered.show_bounding_spheres);

      if (clustered.show_bounding_spheres) {
        ImGui::Indent();

        const char* sphere_modes[] = {"Wireframe", "Solid", "Transparent"};

        int sphere_mode = static_cast<int>(clustered.sphere_display_mode);

        if (ImGui::Combo("Sphere display", &sphere_mode, sphere_modes,
                         IM_ARRAYSIZE(sphere_modes))) {
          clustered.sphere_display_mode =
              static_cast<SphereDisplayMode>(sphere_mode);
        }

        // Transparency settings.
        if (clustered.sphere_display_mode == SphereDisplayMode::kTransparent) {
          ImGui::SliderFloat("Opacity", &clustered.sphere_opacity, 0.0f, 1.0f);

          ImGui::SliderFloat("Rim strength", &clustered.sphere_rim_strength,
                             0.0f, 1.0f);

          ImGui::SliderFloat("Fresnel power", &clustered.sphere_fresnel_power,
                             0.5f, 8.0f);
        }

        ImGui::Checkbox("Show culled spheres", &clustered.show_culled_spheres);

        ImGui::Unindent();
      }
    }

    // General debug visualization.
    if (ImGui::CollapsingHeader("Debug visualization")) {
      ImGui::Checkbox("Instance bounding boxes", &settings.show_bounding_boxes);

      ImGui::Checkbox("Scene bounding box", &settings.show_scene_bounds);

      ImGui::Checkbox("X-ray mode", &settings.debug_xray);
    }
  }

  ImGui::End();
}

}  // namespace renderer