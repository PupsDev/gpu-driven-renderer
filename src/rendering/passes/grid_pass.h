#ifndef RENDERER_RENDERING_PASSES_GRID_PASS_H_
#define RENDERER_RENDERING_PASSES_GRID_PASS_H_

#include "graphics/vertex_array.h"

namespace renderer {

class ShaderLibrary;
struct RenderContext;

class GridPass {
public:
  explicit GridPass(ShaderLibrary& shader_library);

  void Render(const RenderContext& context);

private:
  ShaderLibrary& shader_library_;
  VertexArray vertex_array_;
};

}  // namespace renderer

#endif  // RENDERER_RENDERING_PASSES_GRID_PASS_H_