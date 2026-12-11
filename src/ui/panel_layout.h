#ifndef RENDERER_UI_PANEL_LAYOUT_H_
#define RENDERER_UI_PANEL_LAYOUT_H_

#include <imgui.h>

namespace renderer {

struct PanelRect {
  ImVec2 position;
  ImVec2 size;
};

struct PanelLayout {
  PanelRect application;
  PanelRect scene;
  PanelRect renderer;
  PanelRect statistics;
  PanelRect viewport;

  static PanelLayout Compute();
};

}  // namespace renderer

#endif