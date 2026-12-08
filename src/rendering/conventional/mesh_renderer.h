#ifndef RENDERER_RENDERING_STRATEGIES_MESH_RENDERER_H_
#define RENDERER_RENDERING_STRATEGIES_MESH_RENDERER_H_

#include "graphics/buffer.h"
#include "graphics/vertex_array.h"
#include "rendering/render_context.h"
#include "rendering/renderer.h"
namespace renderer {

class MeshRenderer : public Renderer {
 public:
  explicit MeshRenderer(ShaderLibrary& shader_library);

  void Render(const RenderContext& context,
              RenderStatistics& statistics) override;

 private:
  Buffer vertex_buffer_;
  Buffer index_buffer_;
  VertexArray vertex_array_;
};

}  // namespace renderer

#endif  // RENDERER_RENDERING_STRATEGIES_MESH_RENDERER_H_