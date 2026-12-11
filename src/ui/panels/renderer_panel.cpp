#include "ui/panels/renderer_panel.h"

#include <cstddef>

#include <imgui.h>

#include "rendering/render_settings.h"
#include "ui/widgets/fixed_panel.h"
namespace renderer {
namespace {

// -----------------------------------------------------------------------------
// Generic enum selector.
// -----------------------------------------------------------------------------

template <typename Enum>
struct EnumOption {
  Enum value;
  const char* label;
  const char* description = nullptr;
};

template <typename Enum, std::size_t N>
bool DrawEnumCombo(
    const char* label,
    Enum& value,
    const EnumOption<Enum> (&options)[N]) {
  const char* preview = "Unknown";

  for (const auto& option : options) {
    if (option.value == value) {
      preview = option.label;
      break;
    }
  }

  bool changed = false;

  if (ImGui::BeginCombo(label, preview)) {
    for (const auto& option : options) {
      const bool selected = value == option.value;

      if (ImGui::Selectable(option.label, selected)) {
        value = option.value;
        changed = !selected;
      }

      if (option.description && ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", option.description);
      }

      if (selected) {
        ImGui::SetItemDefaultFocus();
      }
    }

    ImGui::EndCombo();
  }

  return changed;
}

// -----------------------------------------------------------------------------
// Rendering options.
// -----------------------------------------------------------------------------

constexpr EnumOption<RenderMode> kRenderModes[] = {
    {
        RenderMode::kConventional,
        "Conventional",
        "Conventional mesh rendering.",
    },
    {
        RenderMode::kClustered,
        "Clustered",
        "Cluster-based rendering with visibility culling.",
    },
};

constexpr EnumOption<ClusterSubmissionMode> kSubmissionModes[] = {
    {
        ClusterSubmissionMode::kDirect,
        "CPU - Direct",
        "Individual CPU draw submissions.",
    },
    {
        ClusterSubmissionMode::kIndirectCpu,
        "CPU - Indirect",
        "CPU culling and indirect command generation.",
    },
    {
        ClusterSubmissionMode::kIndirectGpu,
        "GPU - Indirect",
        "GPU command generation using per-asset buffers.",
    },
    {
        ClusterSubmissionMode::kIndirectGpuPooled,
        "GPU - Pooled",
        "Shared geometry buffers with per-instance submission.",
    },
    {
        ClusterSubmissionMode::kIndirectGpuScene,
        "GPU - Scene-wide",
        "Scene-wide GPU culling and indirect submission.",
    },
    {
        ClusterSubmissionMode::kIndirectGpuResident,
        "GPU - Resident payloads",
        "Independent geometry residency and GPU address lookup.",
    },
};

constexpr EnumOption<SphereDisplayMode> kSphereModes[] = {
    {SphereDisplayMode::kWireframe, "Wireframe"},
    {SphereDisplayMode::kSolid, "Solid"},
    {SphereDisplayMode::kTransparent, "Transparent"},
};

// -----------------------------------------------------------------------------
// Helpers.
// -----------------------------------------------------------------------------

bool UsesGpuSubmission(ClusterSubmissionMode mode) {
  switch (mode) {
    case ClusterSubmissionMode::kIndirectGpu:
    case ClusterSubmissionMode::kIndirectGpuPooled:
    case ClusterSubmissionMode::kIndirectGpuScene:
    case ClusterSubmissionMode::kIndirectGpuResident:
      return true;

    default:
      return false;
  }
}

void DrawSectionLabel(const char* label) {
  ImGui::Spacing();
  ImGui::TextDisabled("%s", label);
  ImGui::Separator();
}

// -----------------------------------------------------------------------------
// General settings.
// -----------------------------------------------------------------------------

void DrawGeneralSettings(RenderSettings& settings) {
  DrawEnumCombo(
      "Rendering mode",
      settings.mode,
      kRenderModes);

  DrawSectionLabel("General settings");

  ImGui::Checkbox("Wireframe", &settings.wireframe);
  ImGui::Checkbox("Ground grid", &settings.show_grid);
}

// -----------------------------------------------------------------------------
// Cluster submission.
// -----------------------------------------------------------------------------

void DrawSubmissionSettings(ClusterRenderSettings& settings) {
  DrawSectionLabel("Submission");

  DrawEnumCombo(
      "Strategy",
      settings.submission_mode,
      kSubmissionModes);

  if (UsesGpuSubmission(settings.submission_mode)) {
    ImGui::Checkbox(
        "Collect GPU statistics",
        &settings.collect_gpu_statistics);

    if (ImGui::IsItemHovered()) {
      ImGui::SetTooltip(
          "Collect GPU visibility statistics.\n"
          "May introduce additional GPU and readback overhead.");
    }
  }
}

// -----------------------------------------------------------------------------
// Cluster visibility.
// -----------------------------------------------------------------------------

void DrawVisibilitySettings(ClusterRenderSettings& settings) {
  DrawSectionLabel("Visibility");

  ImGui::Checkbox(
      "Frustum culling",
      &settings.frustum_culling);
}

// -----------------------------------------------------------------------------
// Bounding sphere visualization.
// -----------------------------------------------------------------------------

void DrawBoundingSphereSettings(ClusterRenderSettings& settings) {
  ImGui::Checkbox(
      "Bounding spheres",
      &settings.show_bounding_spheres);

  if (!settings.show_bounding_spheres) {
    return;
  }

  ImGui::Indent();

  DrawEnumCombo(
      "Sphere display",
      settings.sphere_display_mode,
      kSphereModes);

  if (settings.sphere_display_mode ==
      SphereDisplayMode::kTransparent) {
    ImGui::SliderFloat(
        "Opacity",
        &settings.sphere_opacity,
        0.0f,
        1.0f);

    ImGui::SliderFloat(
        "Rim strength",
        &settings.sphere_rim_strength,
        0.0f,
        1.0f);

    ImGui::SliderFloat(
        "Fresnel power",
        &settings.sphere_fresnel_power,
        0.5f,
        8.0f);
  }

  ImGui::Checkbox(
      "Show culled spheres",
      &settings.show_culled_spheres);

  ImGui::Unindent();
}

// -----------------------------------------------------------------------------
// Cluster visualization.
// -----------------------------------------------------------------------------

void DrawClusterVisualization(ClusterRenderSettings& settings) {
  DrawSectionLabel("Visualization");

  ImGui::Checkbox(
      "Cluster colors",
      &settings.show_cluster_colors);

    ImGui::Checkbox(
            "Triangle colors",
            &settings.show_triangle_colors);

  DrawBoundingSphereSettings(settings);
}

// -----------------------------------------------------------------------------
// Clustered rendering.
// -----------------------------------------------------------------------------

void DrawClusteredSettings(ClusterRenderSettings& settings) {
  ImGui::Spacing();

  if (!ImGui::CollapsingHeader(
          "Clustered rendering",
          ImGuiTreeNodeFlags_DefaultOpen)) {
    return;
  }

  DrawSubmissionSettings(settings);
  DrawVisibilitySettings(settings);
  DrawClusterVisualization(settings);
}

// -----------------------------------------------------------------------------
// Debug visualization.
// -----------------------------------------------------------------------------

void DrawDebugSettings(RenderSettings& settings) {
  ImGui::Spacing();

  if (!ImGui::CollapsingHeader("Debug visualization")) {
    return;
  }

  ImGui::Checkbox(
      "Instance bounding boxes",
      &settings.show_bounding_boxes);

  ImGui::Checkbox(
      "Scene bounding box",
      &settings.show_scene_bounds);

  ImGui::Checkbox(
      "X-ray mode",
      &settings.debug_xray);
}

}  // namespace

// -----------------------------------------------------------------------------
// Renderer panel.
// -----------------------------------------------------------------------------

void DrawRendererPanel(
    RenderSettings& settings,
    const PanelRect& rect) {
  if (BeginFixedPanel("Renderer", rect)) {
    DrawGeneralSettings(settings);

    switch (settings.mode) {
      case RenderMode::kConventional:
        break;

      case RenderMode::kClustered:
        DrawClusteredSettings(settings.clustered);
      break;

      default:
        break;
    }

    DrawDebugSettings(settings);
  }

  ImGui::End();
}

}  // namespace renderer