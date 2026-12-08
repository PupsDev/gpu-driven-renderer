#ifndef RENDERER_RENDERING_RENDER_STATISTICS_H_
#define RENDERER_RENDERING_RENDER_STATISTICS_H_

#include <cstdint>

namespace renderer {

struct RenderStatistics {
  std::uint64_t frame_index = 0;

  // Timing.
  double frame_time_ms = 0.0;
  double cpu_time_ms = 0.0;
  double gpu_time_ms = 0.0;

  // Scene.
  std::uint64_t total_instances = 0;
  std::uint64_t rendered_instances = 0;

  // Geometry.
  std::uint64_t total_triangles = 0;
  std::uint64_t rendered_triangles = 0;

  // Clusters.
  std::uint64_t total_clusters = 0;
  std::uint64_t visible_clusters = 0;
  std::uint64_t culled_clusters = 0;

  // Rendering.
  std::uint64_t draw_calls = 0;
  std::uint64_t draw_commands = 0;

  // GPU-driven rendering.
  std::uint64_t compute_dispatches = 0;
  std::uint64_t dispatched_instances = 0;

  bool visibility_counts_available = true;

  // Memory.
  std::uint64_t gpu_memory_bytes = 0;

  double GetAverageBatchSize() const {
    if (draw_calls == 0) {
      return 0.0;
    }

    return static_cast<double>(draw_commands) / static_cast<double>(draw_calls);
  }
  double GetFPS() const {
    return frame_time_ms > 0.0 ? 1000.0 / frame_time_ms : 0.0;
  }
  double GetClusterCullingRatio() const {
    if (total_clusters == 0) {
      return 0.0;
    }

    return static_cast<double>(culled_clusters) /
           static_cast<double>(total_clusters);
  }
  double GetTriangleReduction() const {
    if (total_triangles == 0) {
      return 0.0;
    }

    return 1.0 - static_cast<double>(rendered_triangles) /
                     static_cast<double>(total_triangles);
  }

  void Reset() { *this = RenderStatistics{}; }
};

}  // namespace renderer

#endif  // RENDERER_RENDERING_RENDER_STATISTICS_H_