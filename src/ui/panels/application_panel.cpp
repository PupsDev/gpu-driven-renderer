#include "ui/panels/application_panel.h"

#include <imgui.h>

#include "application/application_settings.h"

namespace renderer {

void DrawApplicationPanel(ApplicationSettings& settings) {
  if (ImGui::Begin("Application")) {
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
          settings.vsync
              ? "VSync enabled"
              : "VSync disabled");
            }
  }

  ImGui::End();
}

}  // namespace renderer