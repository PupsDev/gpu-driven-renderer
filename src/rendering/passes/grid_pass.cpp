#include "rendering/passes/grid_pass.h"

#include <glad/glad.h>
#include <glm/glm.hpp>

#include "camera/camera.h"
#include "graphics/shader.h"
#include "graphics/shader_library.h"
#include "rendering/render_context.h"

namespace renderer {

GridPass::GridPass(ShaderLibrary& shader_library)
    : shader_library_(shader_library) {
  shader_library_.Load("grid", "resources/shaders/grid.vert",
                       "resources/shaders/grid.frag");
}

void GridPass::Render(const RenderContext& context) {
  const float aspect_ratio =
      static_cast<float>(context.framebuffer_width) /
      context.framebuffer_height;

  const glm::mat4 view = context.camera.GetViewMatrix();

  const glm::mat4 projection =
      context.camera.GetProjectionMatrix(aspect_ratio);

  const glm::mat4 view_projection = projection * view;

  Shader& shader = shader_library_.Get("grid");

  shader.Bind();

  shader.SetMat4("u_view_projection", view_projection);

  shader.SetMat4("u_inverse_view_projection",
                 glm::inverse(view_projection));

  shader.SetVec3("u_camera_position",
                 context.camera.GetPosition());

  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  glDepthMask(GL_FALSE);

  vertex_array_.Bind();

  glDrawArrays(GL_TRIANGLES, 0, 3);

  vertex_array_.Unbind();

  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);

  shader.Unbind();
}

}  // namespace renderer