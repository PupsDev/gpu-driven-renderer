#include "rendering/conventional/mesh_renderer.h"

#include <glad/glad.h>

#include <iostream>

#include "assets/asset_manager.h"
#include "camera/camera.h"
#include "gpu_mesh.h"
#include "graphics/shader_library.h"
#include "rendering/lighting.h"
#include "rendering/render_context.h"
#include "rendering/render_settings.h"
#include "rendering/render_statistics.h"
#include "scene/scene.h"

namespace renderer {

MeshRenderer::MeshRenderer(ShaderLibrary& shader_library)
    : Renderer(shader_library) {
  try {
    shader_library_.Load("mesh", "resources/shaders/conventional/mesh.vert",
                         "resources/shaders/conventional/mesh.frag");
  } catch (const std::exception& e) {
    std::cerr << "[MeshRenderer] " << e.what() << '\n';
    throw;
  }

  const float vertices[] = {
      -0.5f, -0.5f, 0.0f, 0.5f, -0.5f, 0.0f, 0.0f, 0.5f, 0.0f,
  };

  const GLuint indices[] = {0, 1, 2};

  vertex_buffer_.Allocate(sizeof(vertices), vertices);
  index_buffer_.Allocate(sizeof(indices), indices);

  vertex_array_.SetVertexBuffer(0, vertex_buffer_, 0, 3 * sizeof(float));

  vertex_array_.SetAttribute(0, 0, 3, GL_FLOAT, GL_FALSE, 0);

  vertex_array_.SetIndexBuffer(index_buffer_);
}
void MeshRenderer::Render(const RenderContext& context,
                          RenderStatistics& statistics) {
  Shader& shader = shader_library_.Get("mesh");
  const float aspect_ratio = static_cast<float>(context.framebuffer_width) /
                             context.framebuffer_height;
  shader.Bind();

  UploadLighting(shader, context.scene.lighting());
  shader.SetMat4("u_model", glm::mat4(1.0f));

  shader.SetMat4("u_view", context.camera.GetViewMatrix());

  shader.SetMat4("u_projection",
                 context.camera.GetProjectionMatrix(aspect_ratio));

  glPolygonMode(GL_FRONT_AND_BACK,
                context.settings.wireframe ? GL_LINE : GL_FILL);

  for (const MeshInstance& instance : context.scene.instances()) {
    ++statistics.total_instances;

    if (!context.assets.HasMesh(instance.asset_id)) {
      continue;
    }

    const MeshAsset& asset = context.assets.GetMesh(instance.asset_id);

    const std::uint64_t triangle_count = asset.mesh.geometry.nFaces;

    statistics.total_triangles += triangle_count;

    if (!instance.visible || !asset.gpu_mesh) {
      continue;
    }

    const GpuMesh& gpu_mesh = *asset.gpu_mesh;

    shader.SetMat4("u_model", instance.transform.GetMatrix());

    gpu_mesh.Bind();

    glDrawElements(GL_TRIANGLES, gpu_mesh.index_count(), GL_UNSIGNED_INT,
                   nullptr);

    // Update statistics.
    ++statistics.draw_calls;
    ++statistics.rendered_instances;

    statistics.rendered_triangles += gpu_mesh.index_count() / 3;
  }

  glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

  shader.Unbind();
}

}  // namespace renderer