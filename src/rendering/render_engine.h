#ifndef RENDERER_RENDERING_RENDER_ENGINE_H_
#define RENDERER_RENDERING_RENDER_ENGINE_H_

#include <memory>
#include <cstdint>

#include "graphics/shader_library.h"
#include "rendering/renderer.h"
#include "rendering/render_statistics.h"
#include "rendering/passes/grid_pass.h"
#include "rendering/passes/debug_pass.h"

namespace renderer {

struct RenderContext;

class RenderEngine {
public:
 RenderEngine();

 void Render(const RenderContext& context);

 const RenderStatistics& statistics() const {
  return statistics_;
 }

private:
 ShaderLibrary shader_library_;

 GridPass grid_pass_;
 DebugPass debug_pass_;

 std::unique_ptr<Renderer> mesh_renderer_;
 std::unique_ptr<Renderer> cluster_renderer_;

 RenderStatistics statistics_;

 std::uint64_t frame_index_ = 0;
};

}  // namespace renderer

#endif