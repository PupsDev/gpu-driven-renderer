#include "rendering/passes/debug_pass.h"

#include <glad/glad.h>

#include <array>
#include <cmath>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>

#include "assets/asset_manager.h"
#include "camera/camera.h"
#include "geometry/bounding_box.h"
#include "geometry/frustum.h"
#include "graphics/shader.h"
#include "graphics/shader_library.h"
#include "rendering/render_context.h"
#include "rendering/render_settings.h"
#include "scene/scene.h"

namespace renderer {
void DebugPass::InitializeSolidSphere() {
  constexpr int kStacks = 16;
  constexpr int kSlices = 32;

  std::vector<glm::vec3> vertices;
  vertices.reserve(6 * kStacks * kSlices);

  const auto point = [](float theta, float phi) {
    return glm::vec3(std::sin(theta) * std::cos(phi), std::cos(theta),
                     std::sin(theta) * std::sin(phi));
  };

  for (int i = 0; i < kStacks; ++i) {
    const float theta0 = glm::pi<float>() * i / kStacks;

    const float theta1 = glm::pi<float>() * (i + 1) / kStacks;

    for (int j = 0; j < kSlices; ++j) {
      const float phi0 = glm::two_pi<float>() * j / kSlices;

      const float phi1 = glm::two_pi<float>() * (j + 1) / kSlices;

      const glm::vec3 p00 = point(theta0, phi0);
      const glm::vec3 p01 = point(theta0, phi1);
      const glm::vec3 p10 = point(theta1, phi0);
      const glm::vec3 p11 = point(theta1, phi1);

      if (i != 0) {
        vertices.push_back(p00);
        vertices.push_back(p01);
        vertices.push_back(p10);
      }

      if (i != kStacks - 1) {
        vertices.push_back(p01);
        vertices.push_back(p11);
        vertices.push_back(p10);
      }
    }
  }

  solid_sphere_vertex_count_ = static_cast<GLsizei>(vertices.size());

  solid_sphere_vertex_buffer_.Allocate(vertices.size() * sizeof(glm::vec3),
                                       vertices.data(), GL_STATIC_DRAW);

  solid_sphere_vertex_array_.SetVertexBuffer(0, solid_sphere_vertex_buffer_, 0,
                                             sizeof(glm::vec3));

  solid_sphere_vertex_array_.SetAttribute(0, 0, 3, GL_FLOAT, GL_FALSE, 0);
}
void DebugPass::InitializeWireframeSphere() {
  constexpr int kSegments = 64;

  std::vector<glm::vec3> vertices;
  vertices.reserve(3 * kSegments * 2);

  for (int i = 0; i < kSegments; ++i) {
    const float a = glm::two_pi<float>() * i / kSegments;

    const float b = glm::two_pi<float>() * (i + 1) / kSegments;

    const float ca = std::cos(a);
    const float sa = std::sin(a);

    const float cb = std::cos(b);
    const float sb = std::sin(b);

    // XY circle.
    vertices.emplace_back(ca, sa, 0.0f);
    vertices.emplace_back(cb, sb, 0.0f);

    // XZ circle.
    vertices.emplace_back(ca, 0.0f, sa);
    vertices.emplace_back(cb, 0.0f, sb);

    // YZ circle.
    vertices.emplace_back(0.0f, ca, sa);
    vertices.emplace_back(0.0f, cb, sb);
  }

  wireframe_sphere_vertex_count_ = static_cast<GLsizei>(vertices.size());

  wireframe_sphere_vertex_buffer_.Allocate(vertices.size() * sizeof(glm::vec3),
                                           vertices.data(), GL_STATIC_DRAW);

  wireframe_sphere_vertex_array_.SetVertexBuffer(
      0, wireframe_sphere_vertex_buffer_, 0, sizeof(glm::vec3));

  wireframe_sphere_vertex_array_.SetAttribute(0, 0, 3, GL_FLOAT, false, 0);
}
void DebugPass::DrawSphere(Shader& shader, const BoundingSphere& sphere,
                           const glm::vec3& color, SphereDisplayMode mode) {
  if (!sphere.IsValid() || sphere.radius <= 0.0f) {
    return;
  }

  const glm::mat4 model = glm::translate(glm::mat4(1.0f), sphere.center) *
                          glm::scale(glm::mat4(1.0f), glm::vec3(sphere.radius));

  shader.SetMat4("u_model", model);
  shader.SetVec3("u_color", color);

  switch (mode) {
    case SphereDisplayMode::kWireframe:
      glDrawArrays(GL_LINES, 0, wireframe_sphere_vertex_count_);
      break;

    case SphereDisplayMode::kSolid:
    case SphereDisplayMode::kTransparent:
      glDrawArrays(GL_TRIANGLES, 0, solid_sphere_vertex_count_);
      break;
  }
}
DebugPass::DebugPass(ShaderLibrary& shader_library)
    : shader_library_(shader_library) {
  shader_library_.Load("debug", "resources/shaders/debug.vert",
                       "resources/shaders/debug.frag");

  shader_library_.Load("sphere", "resources/shaders/debug/sphere.vert",
                       "resources/shaders/debug/sphere.frag");

  InitializeCube();
  InitializeWireframeSphere();
  InitializeSolidSphere();
}
void DebugPass::DrawClusterSpheres(const RenderContext& context, Shader& shader,
                                   const glm::mat4& view_projection) {
  const Frustum frustum = Frustum::FromMatrix(view_projection);

  const auto& settings = context.settings.clustered;

  for (const MeshInstance& instance : context.scene.instances()) {
    if (!instance.visible || !context.assets.HasMesh(instance.asset_id)) {
      continue;
    }

    const MeshAsset& asset = context.assets.GetMesh(instance.asset_id);

    if (!asset.clustered) {
      continue;
    }

    const glm::mat4 model = instance.transform.GetMatrix();

    for (const Cluster& cluster : asset.clustered->mesh.clusters) {
      if (!cluster.sphere.IsValid()) {
        continue;
      }

      const BoundingSphere world_sphere =
          cluster.sphere.Transformed(model, instance.transform.scale);

      const bool visible =
          !settings.frustum_culling || frustum.Intersects(world_sphere);

      if (!visible && !settings.show_culled_spheres) {
        continue;
      }

      const glm::vec3 color =
          visible ? glm::vec3(0.2f, 1.0f, 0.3f) : glm::vec3(1.0f, 0.2f, 0.2f);

      DrawSphere(shader, world_sphere, color, settings.sphere_display_mode);
    }
  }
}
void DebugPass::Render(const RenderContext& context) {
  const auto& settings = context.settings;

  if (!settings.show_bounding_boxes && !settings.show_scene_bounds &&
      !settings.clustered.show_bounding_spheres) {
    return;
  }

  if (context.framebuffer_width <= 0 || context.framebuffer_height <= 0) {
    return;
  }

  const float aspect_ratio = static_cast<float>(context.framebuffer_width) /
                             context.framebuffer_height;

  const glm::mat4 view_projection =
      context.camera.GetProjectionMatrix(aspect_ratio) *
      context.camera.GetViewMatrix();

  Shader& shader = shader_library_.Get("debug");

  // Preserve previous depth state.
  const GLboolean depth_test = glIsEnabled(GL_DEPTH_TEST);

  GLboolean depth_mask;
  glGetBooleanv(GL_DEPTH_WRITEMASK, &depth_mask);

  if (settings.debug_xray) {
    glDisable(GL_DEPTH_TEST);
  } else {
    glEnable(GL_DEPTH_TEST);
  }

  glDepthMask(GL_FALSE);

  shader.Bind();
  shader.SetMat4("u_view_projection", view_projection);

  // Bounding boxes.
  if (settings.show_bounding_boxes || settings.show_scene_bounds) {
    cube_vertex_array_.Bind();

    // Individual instance bounding boxes.
    if (settings.show_bounding_boxes) {
      for (const MeshInstance& instance : context.scene.instances()) {
        if (!instance.visible || !context.assets.HasMesh(instance.asset_id)) {
          continue;
        }

        const MeshAsset& asset = context.assets.GetMesh(instance.asset_id);

        const BoundingBox bounds =
            asset.bounds.Transformed(instance.transform.GetMatrix());

        DrawBoundingBox(shader, bounds, glm::vec3(0.2f, 0.9f, 0.3f));
      }
    }

    // Entire scene bounding box.
    if (settings.show_scene_bounds) {
      const BoundingBox bounds = context.scene.GetBounds(context.assets);

      DrawBoundingBox(shader, bounds, glm::vec3(1.0f, 0.65f, 0.1f));
    }

    cube_vertex_array_.Unbind();
  }

  // Cluster bounding spheres.
  // Cluster bounding spheres.
  if (settings.clustered.show_bounding_spheres) {
    const auto& clustered = settings.clustered;
    const auto mode = clustered.sphere_display_mode;

    if (mode == SphereDisplayMode::kWireframe) {
      wireframe_sphere_vertex_array_.Bind();

      DrawClusterSpheres(context, shader, view_projection);

      wireframe_sphere_vertex_array_.Unbind();

    } else {
      const bool transparent = mode == SphereDisplayMode::kTransparent;

      Shader& sphere_shader = shader_library_.Get("sphere");

      // Preserve OpenGL state.
      const GLboolean blend_enabled = glIsEnabled(GL_BLEND);

      const GLboolean cull_enabled = glIsEnabled(GL_CULL_FACE);

      GLint blend_src_rgb;
      GLint blend_dst_rgb;
      GLint blend_src_alpha;
      GLint blend_dst_alpha;

      glGetIntegerv(GL_BLEND_SRC_RGB, &blend_src_rgb);
      glGetIntegerv(GL_BLEND_DST_RGB, &blend_dst_rgb);
      glGetIntegerv(GL_BLEND_SRC_ALPHA, &blend_src_alpha);
      glGetIntegerv(GL_BLEND_DST_ALPHA, &blend_dst_alpha);

      glDisable(GL_CULL_FACE);

      if (transparent) {
        glEnable(GL_BLEND);

        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glDepthMask(GL_FALSE);
      } else {
        glDisable(GL_BLEND);

        glDepthMask(settings.debug_xray ? GL_FALSE : GL_TRUE);
      }

      sphere_shader.Bind();

      sphere_shader.SetMat4("u_view_projection", view_projection);

      sphere_shader.SetVec3("u_camera_position", context.camera.GetPosition());

      sphere_shader.SetFloat("u_opacity",
                             transparent ? clustered.sphere_opacity : 1.0f);

      sphere_shader.SetFloat(
          "u_rim_strength", transparent ? clustered.sphere_rim_strength : 0.0f);

      sphere_shader.SetFloat("u_fresnel_power", clustered.sphere_fresnel_power);

      solid_sphere_vertex_array_.Bind();

      DrawClusterSpheres(context, sphere_shader, view_projection);

      solid_sphere_vertex_array_.Unbind();

      sphere_shader.Unbind();

      // Restore OpenGL state.
      glBlendFuncSeparate(blend_src_rgb, blend_dst_rgb, blend_src_alpha,
                          blend_dst_alpha);

      if (blend_enabled) {
        glEnable(GL_BLEND);
      } else {
        glDisable(GL_BLEND);
      }

      if (cull_enabled) {
        glEnable(GL_CULL_FACE);
      } else {
        glDisable(GL_CULL_FACE);
      }

      glDepthMask(GL_FALSE);

      shader.Bind();
    }
  }

  shader.Unbind();

  // Restore previous depth state.
  glDepthMask(depth_mask);

  if (depth_test) {
    glEnable(GL_DEPTH_TEST);
  } else {
    glDisable(GL_DEPTH_TEST);
  }
}
void DebugPass::DrawBoundingBox(Shader& shader, const BoundingBox& bounds,
                                const glm::vec3& color) {
  if (!bounds.IsValid()) {
    return;
  }

  const glm::mat4 model = glm::translate(glm::mat4(1.0f), bounds.GetCenter()) *
                          glm::scale(glm::mat4(1.0f), bounds.GetSize());

  shader.SetMat4("u_model", model);
  shader.SetVec3("u_color", color);

  glDrawElements(GL_LINES, 24, GL_UNSIGNED_INT, nullptr);
}
void DebugPass::InitializeCube() {
  constexpr std::array<float, 24> vertices = {
      -0.5f, -0.5f, -0.5f, 0.5f,  -0.5f, -0.5f,
      0.5f,  0.5f,  -0.5f, -0.5f, 0.5f,  -0.5f,

      -0.5f, -0.5f, 0.5f,  0.5f,  -0.5f, 0.5f,
      0.5f,  0.5f,  0.5f,  -0.5f, 0.5f,  0.5f};

  constexpr std::array<GLuint, 24> indices = {// Back face.
                                              0, 1, 1, 2, 2, 3, 3, 0,

                                              // Front face.
                                              4, 5, 5, 6, 6, 7, 7, 4,

                                              // Connecting edges.
                                              0, 4, 1, 5, 2, 6, 3, 7};

  cube_vertex_buffer_.Allocate(sizeof(vertices), vertices.data());

  cube_index_buffer_.Allocate(sizeof(indices), indices.data());

  cube_vertex_array_.SetVertexBuffer(0, cube_vertex_buffer_, 0,
                                     3 * sizeof(float));

  cube_vertex_array_.SetAttribute(0, 0, 3, GL_FLOAT, GL_FALSE, 0);

  cube_vertex_array_.SetIndexBuffer(cube_index_buffer_);
}

}  // namespace renderer