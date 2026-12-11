#include "ui/panels/application_panel.h"

#include <imgui.h>
#include <ui/widgets/fixed_panel.h>

#include "application/application_settings.h"

namespace renderer {

void DrawApplicationPanel(
    ApplicationSettings& settings,
    const PanelRect& rect) {
  if (BeginFixedPanel("Application", rect)) {
    if (ImGui::CollapsingHeader(
            "Performance",
            ImGuiTreeNodeFlags_DefaultOpen)) {
      ImGui::Checkbox("VSync", &settings.vsync);

      if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Synchronize frame presentation with "
            "the monitor refresh rate.");
      }

      ImGui::TextDisabled(
          "%s",
          settings.vsync
              ? "VSync enabled"
              : "VSync disabled");
            }
  }

  ImGui::End();
}

}  // namespace renderer