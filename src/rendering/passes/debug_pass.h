#ifndef RENDERER_RENDERING_PASSES_DEBUG_PASS_H_
#define RENDERER_RENDERING_PASSES_DEBUG_PASS_H_

#include <glm/glm.hpp>

#include "geometry/bounding_sphere.h"
#include "graphics/buffer.h"
#include "graphics/vertex_array.h"
#include "rendering/render_settings.h"

namespace renderer {

class Shader;
class ShaderLibrary;
class BoundingBox;
struct RenderContext;

class DebugPass {
 public:
  explicit DebugPass(ShaderLibrary& shader_library);

  void Render(const RenderContext& context);

 private:
  void InitializeWireframeSphere();
  void InitializeSolidSphere();

  void DrawSphere(Shader& shader, const BoundingSphere& sphere,
                  const glm::vec3& color, SphereDisplayMode mode);

  void DrawClusterSpheres(const RenderContext& context, Shader& shader,
                          const glm::mat4& view_projection);

  // Wireframe sphere.
  Buffer wireframe_sphere_vertex_buffer_;
  VertexArray wireframe_sphere_vertex_array_;
  GLsizei wireframe_sphere_vertex_count_ = 0;

  // Solid sphere.
  Buffer solid_sphere_vertex_buffer_;
  VertexArray solid_sphere_vertex_array_;
  GLsizei solid_sphere_vertex_count_ = 0;

  void InitializeCube();

  void DrawBoundingBox(Shader& shader, const BoundingBox& bounds,
                       const glm::vec3& color);

  ShaderLibrary& shader_library_;

  Buffer cube_vertex_buffer_;
  Buffer cube_index_buffer_;
  VertexArray cube_vertex_array_;
};

}  // namespace renderer

#endif  // RENDERER_RENDERING_PASSES_DEBUG_PASS_H_