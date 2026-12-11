#include "ui/panels/statistics_panel.h"

#include <imgui.h>

#include <algorithm>
#include <numeric>

#include "rendering/render_statistics.h"
#include "ui/widgets/fixed_panel.h"
namespace renderer {

void StatisticsPanel::Draw(const RenderStatistics& statistics, const PanelRect& rect) {

  // Update frame-time history.
  if (statistics.frame_time_ms > 0.0) {
    frame_times_[history_offset_] =
        static_cast<float>(statistics.frame_time_ms);

    history_offset_ = (history_offset_ + 1) % kHistorySize;

    history_count_ = std::min(history_count_ + 1, kHistorySize);
  }

  const float average_frame_time =
      history_count_ > 0
          ? std::accumulate(frame_times_.begin(),
                            frame_times_.begin() + history_count_, 0.0f) /
                history_count_
          : 0.0f;

  const float average_fps =
      average_frame_time > 0.0f ? 1000.0f / average_frame_time : 0.0f;

    if (BeginFixedPanel("Statistics", rect)) {
    ImGui::Text("FPS: %.1f", average_fps);

    ImGui::Text("Frame time: %.3f ms", statistics.frame_time_ms);

    ImGui::Text("CPU render: %.3f ms", statistics.cpu_time_ms);

    if (history_count_ > 0) {
      ImGui::PlotLines("##FrameTimes", frame_times_.data(), history_count_,
                       history_count_ == kHistorySize ? history_offset_ : 0,
                       "Frame time (ms)", 0.0f, FLT_MAX, ImVec2(0, 80));
    }

    ImGui::Separator();

    if (ImGui::CollapsingHeader("Scene", ImGuiTreeNodeFlags_DefaultOpen)) {
      ImGui::Text("Instances: %llu",
                  static_cast<unsigned long long>(statistics.total_instances));

      ImGui::Text(
          "Rendered instances: %llu",
          static_cast<unsigned long long>(statistics.rendered_instances));

      ImGui::Text("Draw calls: %llu",
                  static_cast<unsigned long long>(statistics.draw_calls));

      ImGui::Text("Draw commands: %llu",
                  static_cast<unsigned long long>(statistics.draw_commands));

      ImGui::Text("Average batch size: %.2f", statistics.GetAverageBatchSize());
    }

    if (ImGui::CollapsingHeader("Geometry", ImGuiTreeNodeFlags_DefaultOpen)) {
      ImGui::Text("Total triangles: %llu",
                  static_cast<unsigned long long>(statistics.total_triangles));

      ImGui::Text(
          "Rendered triangles: %llu",
          static_cast<unsigned long long>(statistics.rendered_triangles));

      ImGui::Text("Reduction: %.2f%%",
                  100.0 * statistics.GetTriangleReduction());
    }

    if (ImGui::CollapsingHeader("Clusters")) {
      ImGui::Text("Total: %llu",
                  static_cast<unsigned long long>(statistics.total_clusters));

      ImGui::Text("Visible: %llu",
                  static_cast<unsigned long long>(statistics.visible_clusters));

      ImGui::Text("Culled: %llu",
                  static_cast<unsigned long long>(statistics.culled_clusters));
      ImGui::Text("Culling ratio: %.2f%%",
                  statistics.GetClusterCullingRatio() * 100.0);
    }
  }

  ImGui::End();
}

}  // namespace renderer