#ifndef RENDERER_UI_WIDGETS_FIXED_PANEL_H_
#define RENDERER_UI_WIDGETS_FIXED_PANEL_H_

#include <imgui.h>

#include "ui/panel_layout.h"

namespace renderer {

inline bool BeginFixedPanel(
    const char* name,
    const PanelRect& rect) {
  ImGui::SetNextWindowPos(
      rect.position,
      ImGuiCond_Always);

  ImGui::SetNextWindowSize(
      rect.size,
      ImGuiCond_Always);

  constexpr ImGuiWindowFlags kFlags =
      ImGuiWindowFlags_NoMove |
      ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse |
      ImGuiWindowFlags_NoSavedSettings;

  return ImGui::Begin(name, nullptr, kFlags);
}

}  // namespace renderer

#endif