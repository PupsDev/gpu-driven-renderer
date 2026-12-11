#include "ui/panel_layout.h"

#include <algorithm>

namespace renderer {

PanelLayout PanelLayout::Compute() {
  const ImGuiViewport* viewport =
      ImGui::GetMainViewport();

  const ImVec2 origin = viewport->WorkPos;
  const ImVec2 size = viewport->WorkSize;

  const float width = size.x;
  const float height = size.y;

  const float left_width =
      std::min(
          std::clamp(width * 0.18f, 240.0f, 340.0f),
          width * 0.30f);

  const float right_width =
      std::min(
          std::clamp(width * 0.22f, 300.0f, 440.0f),
          width * 0.35f);

  const float application_height = height * 0.30f;
  const float renderer_height = height * 0.60f;

  const float right_x =
      origin.x + width - right_width;

  PanelLayout layout;

  layout.application = {
    origin,
    ImVec2(left_width, application_height),
};

  layout.scene = {
    ImVec2(origin.x, origin.y + application_height),
    ImVec2(left_width, height - application_height),
};

  layout.renderer = {
    ImVec2(right_x, origin.y),
    ImVec2(right_width, renderer_height),
};

  layout.statistics = {
    ImVec2(right_x, origin.y + renderer_height),
    ImVec2(right_width, height - renderer_height),
};

  layout.viewport = {
    ImVec2(origin.x + left_width, origin.y),
    ImVec2(width - left_width - right_width, height),
};

  return layout;
}

}  // namespace renderer