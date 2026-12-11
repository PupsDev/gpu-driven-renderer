#ifndef RENDERER_UI_PANELS_APPLICATION_PANEL_H_
#define RENDERER_UI_PANELS_APPLICATION_PANEL_H_

#include "ui/panel_layout.h"

namespace renderer {

    struct ApplicationSettings;
    struct PartitionSettings;

    class Camera;
    class CameraAnimationController;

    void DrawApplicationPanel(
            ApplicationSettings& settings,
            Camera& camera,
            CameraAnimationController& animation,
            const PanelRect& rect);

    void DrawPartitioningPanel(
            PartitionSettings& settings);

    void DrawAnimationPanel(
            Camera& camera,
            CameraAnimationController& animation);

} // namespace renderer

#endif