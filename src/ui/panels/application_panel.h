#ifndef RENDERER_UI_PANELS_APPLICATION_PANEL_H_
#define RENDERER_UI_PANELS_APPLICATION_PANEL_H_
#include "ui/panel_layout.h"
namespace renderer {

struct ApplicationSettings;

void DrawApplicationPanel(
    ApplicationSettings& settings,
    const PanelRect& rect);

}  // namespace renderer

#endif