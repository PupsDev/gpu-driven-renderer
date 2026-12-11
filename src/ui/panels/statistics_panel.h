#ifndef RENDERER_UI_PANELS_STATISTICS_PANEL_H_
#define RENDERER_UI_PANELS_STATISTICS_PANEL_H_

#include <ui/panel_layout.h>

#include <array>

namespace renderer {

struct RenderStatistics;

class StatisticsPanel {
public:
  void Draw(
      const RenderStatistics& statistics,
      const PanelRect& rect);

private:
  static constexpr int kHistorySize = 240;

  std::array<float, kHistorySize> frame_times_{};

  int history_offset_ = 0;
  int history_count_ = 0;
};

}  // namespace renderer

#endif  // RENDERER_UI_PANELS_STATISTICS_PANEL_H_