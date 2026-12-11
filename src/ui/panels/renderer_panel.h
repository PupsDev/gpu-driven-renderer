#ifndef RENDERER_UI_PANELS_RENDERER_PANEL_H_
#define RENDERER_UI_PANELS_RENDERER_PANEL_H_
#include <ui/panel_layout.h>

namespace renderer {

struct RenderSettings;

void DrawRendererPanel(
    RenderSettings& settings,
    const PanelRect& rect);

}  // namespace renderer

#endif  // RENDERER_UI_PANELS_RENDERER_PANEL_H_