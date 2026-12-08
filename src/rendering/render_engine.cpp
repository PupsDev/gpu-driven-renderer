#include "rendering/render_engine.h"

#include <glad/glad.h>

#include <chrono>

#include "rendering/clustered/cluster_renderer.h"
#include "rendering/conventional/mesh_renderer.h"
#include "rendering/render_context.h"
#include "rendering/render_settings.h"

namespace renderer {

RenderEngine::RenderEngine()
    : grid_pass_(shader_library_),
      debug_pass_(shader_library_),
      mesh_renderer_(std::make_unique<MeshRenderer>(shader_library_)),
      cluster_renderer_(std::make_unique<ClusterRenderer>(shader_library_)) {
  glEnable(GL_DEPTH_TEST);
}

void RenderEngine::Render(const RenderContext& context) {
  using Clock = std::chrono::steady_clock;

  const auto start = Clock::now();

  statistics_.Reset();

  statistics_.frame_index = frame_index_;

  statistics_.frame_time_ms = context.delta_time * 1000.0;

  if (context.framebuffer_width <= 0 || context.framebuffer_height <= 0) {
    return;
  }

  glViewport(0, 0, context.framebuffer_width, context.framebuffer_height);

  glClearColor(0.12f, 0.12f, 0.12f, 1.0f);

  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  switch (context.settings.mode) {
    case RenderMode::kConventional:
      mesh_renderer_->Render(context, statistics_);
      break;

    case RenderMode::kClustered:
      cluster_renderer_->Render(context, statistics_);
      break;

    case RenderMode::kHlod:
      // Not implemented yet: conventional fallback.
      mesh_renderer_->Render(context, statistics_);
      break;
  }

  if (context.settings.show_grid) {
    grid_pass_.Render(context);
  }

  debug_pass_.Render(context);

  statistics_.cpu_time_ms =
      std::chrono::duration<double, std::milli>(Clock::now() - start).count();

  ++frame_index_;
}

}  // namespace renderer