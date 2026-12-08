#include "rendering/clustered/cluster_renderer.h"

#include <glad/glad.h>

#include <cstdint>
#include <glm/glm.hpp>
#include <iostream>

#include "assets/asset_manager.h"
#include "camera/camera.h"
#include "geometry/bounding_sphere.h"
#include "geometry/frustum.h"
#include "graphics/shader.h"
#include "graphics/shader_library.h"
#include "rendering/lighting.h"
#include "rendering/render_context.h"
#include "rendering/render_settings.h"
#include "rendering/render_statistics.h"
#include "scene/scene.h"

namespace renderer {

namespace {

glm::vec3 GetClusterColor(std::uint32_t id) {
  id ^= id >> 16;
  id *= 0x7feb352du;
  id ^= id >> 15;
  id *= 0x846ca68bu;
  id ^= id >> 16;

  const glm::vec3 color(static_cast<float>(id & 255u),
                        static_cast<float>((id >> 8) & 255u),
                        static_cast<float>((id >> 16) & 255u));

  return glm::vec3(0.25f) + 0.75f * color / 255.0f;
}

}  // namespace

ClusterRenderer::ClusterRenderer(ShaderLibrary& shader_library)
    : Renderer(shader_library),
      gpu_statistics_readback_(sizeof(GpuCullingStatistics)) {
  shader_library_.Load("cluster", "resources/shaders/clustered/cluster.vert",
                       "resources/shaders/clustered/cluster.frag");

  shader_library_.Load("cluster_indirect",
                       "resources/shaders/clustered/cluster_indirect.vert",
                       "resources/shaders/clustered/cluster_indirect.frag");

  shader_library_.LoadCompute(
      "cluster_culling", "resources/shaders/clustered/cluster_culling.comp");
}
void ClusterRenderer::Render(const RenderContext& context,
                             RenderStatistics& statistics) {
  switch (context.settings.clustered.submission_mode) {
    case ClusterSubmissionMode::kDirect:
      RenderDirect(context, statistics);
      break;

    case ClusterSubmissionMode::kIndirectCpu:
      RenderIndirectCpu(context, statistics);
      break;

    case ClusterSubmissionMode::kIndirectGpu:
      // Temporary fallback until GPU culling is implemented.
      RenderIndirectGpu(context, statistics);
      break;
  }
}

void ClusterRenderer::RenderIndirectCpu(const RenderContext& context,
                                        RenderStatistics& statistics) {
  if (context.framebuffer_width <= 0 || context.framebuffer_height <= 0) {
    return;
  }

  const auto& settings = context.settings.clustered;

  Shader& shader = shader_library_.Get("cluster_indirect");

  const float aspect_ratio = static_cast<float>(context.framebuffer_width) /
                             context.framebuffer_height;

  const glm::mat4 view = context.camera.GetViewMatrix();

  const glm::mat4 projection = context.camera.GetProjectionMatrix(aspect_ratio);

  const Frustum frustum = Frustum::FromMatrix(projection * view);

  shader.Bind();

  shader.SetMat4("u_view", view);
  shader.SetMat4("u_projection", projection);

  shader.SetInt("u_show_cluster_colors", settings.show_cluster_colors ? 1 : 0);

  UploadLighting(shader, context.scene.lighting());

  glPolygonMode(GL_FRONT_AND_BACK,
                context.settings.wireframe ? GL_LINE : GL_FILL);

  // Process each scene instance.
  for (const MeshInstance& instance : context.scene.instances()) {
    ++statistics.total_instances;

    if (!context.assets.HasMesh(instance.asset_id)) {
      continue;
    }

    const MeshAsset& asset = context.assets.GetMesh(instance.asset_id);

    statistics.total_triangles += asset.mesh.geometry.nFaces;

    if (!instance.visible || !asset.clustered) {
      continue;
    }

    const ClusteredRepresentation& representation = *asset.clustered;

    const auto& clusters = representation.mesh.clusters;

    if (clusters.size() > std::numeric_limits<std::uint32_t>::max()) {
      throw std::runtime_error("Too many clusters");
    }

    const glm::mat4 model = instance.transform.GetMatrix();

    // Reuse the CPU command storage.
    commands_.clear();
    commands_.reserve(clusters.size());

    // --------------------------------------------------------
    // CPU visibility and command generation.
    // --------------------------------------------------------

    for (std::size_t i = 0; i < clusters.size(); ++i) {
      const Cluster& cluster = clusters[i];

      if (cluster.index_count == 0) {
        continue;
      }

      ++statistics.total_clusters;

      // Frustum culling.
      if (settings.frustum_culling) {
        const BoundingSphere world_sphere =
            cluster.sphere.Transformed(model, instance.transform.scale);

        if (!frustum.Intersects(world_sphere)) {
          ++statistics.culled_clusters;
          continue;
        }
      }

      // Generate one command for this visible cluster.
      DrawElementsIndirectCommand command;

      command.count = cluster.index_count;
      command.instance_count = 1;
      command.first_index = cluster.first_index;
      command.base_vertex = 0;

      // Preserve the original cluster identity.
      command.base_instance = static_cast<std::uint32_t>(i);

      commands_.push_back(command);

      ++statistics.visible_clusters;

      statistics.rendered_triangles += cluster.triangle_count();
    }

    // Nothing to draw for this instance.
    if (commands_.empty()) {
      continue;
    }

    // --------------------------------------------------------
    // GPU submission.
    // --------------------------------------------------------

    shader.SetMat4("u_model", model);

    representation.gpu_mesh.Bind();

    indirect_draw_buffer_.Upload(commands_);
    indirect_draw_buffer_.Bind();

    glMultiDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT, nullptr,
                                indirect_draw_buffer_.command_count(),
                                sizeof(DrawElementsIndirectCommand));

    indirect_draw_buffer_.Unbind();

    representation.gpu_mesh.Unbind();

    // --------------------------------------------------------
    // Statistics.
    // --------------------------------------------------------

    ++statistics.rendered_instances;
    ++statistics.draw_calls;

    statistics.draw_commands += commands_.size();
  }

  glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

  shader.Unbind();
}

void ClusterRenderer::RenderIndirectGpu(const RenderContext& context,
                                        RenderStatistics& statistics) {
  if (context.framebuffer_width <= 0 || context.framebuffer_height <= 0) {
    return;
  }

  constexpr GLuint kWorkgroupSize = 256;

  constexpr GLuint kClusterBinding = 0;
  constexpr GLuint kCommandBinding = 1;
  constexpr GLuint kStatisticsBinding = 2;

  constexpr std::uint64_t kStatisticsInterval = 10;

  const auto& settings = context.settings.clustered;

  Shader& compute_shader = shader_library_.Get("cluster_culling");

  Shader& render_shader = shader_library_.Get("cluster_indirect");

  // ----------------------------------------------------------
  // Camera matrices.
  // ----------------------------------------------------------

  const float aspect_ratio = static_cast<float>(context.framebuffer_width) /
                             context.framebuffer_height;

  const glm::mat4 view = context.camera.GetViewMatrix();

  const glm::mat4 projection = context.camera.GetProjectionMatrix(aspect_ratio);

  const Frustum frustum = Frustum::FromMatrix(projection * view);

  // ----------------------------------------------------------
  // Frame-level compute uniforms.
  // ----------------------------------------------------------

  compute_shader.SetInt("u_frustum_culling", settings.frustum_culling ? 1 : 0);

  for (std::size_t i = 0; i < frustum.planes.size(); ++i) {
    compute_shader.SetVec4("u_frustum_planes[" + std::to_string(i) + "]",
                           frustum.planes[i]);
  }

  // ----------------------------------------------------------
  // Frame-level rendering uniforms.
  // ----------------------------------------------------------

  render_shader.SetMat4("u_view", view);
  render_shader.SetMat4("u_projection", projection);

  render_shader.SetInt("u_show_cluster_colors",
                       settings.show_cluster_colors ? 1 : 0);

  UploadLighting(render_shader, context.scene.lighting());

  glPolygonMode(GL_FRONT_AND_BACK,
                context.settings.wireframe ? GL_LINE : GL_FILL);

  // ----------------------------------------------------------
  // Asynchronous GPU statistics.
  // ----------------------------------------------------------

  bool collect_statistics = false;

  if (settings.collect_gpu_statistics) {
    // Retrieve at most one completed result per frame.
    GpuCullingStatistics gpu_statistics{};

    if (gpu_statistics_readback_.TryRead(&gpu_statistics)) {
      last_gpu_statistics_ = gpu_statistics;
    }

    // Collect statistics periodically.
    const bool sample_this_frame =
        (statistics_frame_counter_++ % kStatisticsInterval) == 0;

    // Acquire a slot only when needed.
    if (sample_this_frame) {
      collect_statistics = gpu_statistics_readback_.BeginWrite();
    }

    if (collect_statistics) {
      const GLuint zero = 0;

      // Reset all GPU statistics counters.
      glClearNamedBufferData(gpu_statistics_readback_.id(), GL_R32UI,
                             GL_RED_INTEGER, GL_UNSIGNED_INT, &zero);

      gpu_statistics_readback_.BindAsStorage(kStatisticsBinding);
    }
  }

  // Disable atomic operations when not collecting statistics.
  compute_shader.SetInt("u_collect_statistics", collect_statistics ? 1 : 0);

  // ----------------------------------------------------------
  // Scene instances.
  // ----------------------------------------------------------

  for (const MeshInstance& instance : context.scene.instances()) {
    ++statistics.total_instances;

    if (!context.assets.HasMesh(instance.asset_id)) {
      continue;
    }

    const MeshAsset& asset = context.assets.GetMesh(instance.asset_id);

    statistics.total_triangles += asset.mesh.geometry.nFaces;

    if (!instance.visible || !asset.clustered) {
      continue;
    }

    const ClusteredRepresentation& representation = *asset.clustered;

    const GLsizei cluster_count = representation.gpu_mesh.cluster_count();

    if (cluster_count <= 0) {
      continue;
    }

    statistics.total_clusters += cluster_count;

    const glm::mat4 model = instance.transform.GetMatrix();

    const glm::vec3 scale = glm::abs(instance.transform.scale);

    const float max_scale = std::max({scale.x, scale.y, scale.z});

    // --------------------------------------------------------
    // 1. Prepare indirect command storage.
    // --------------------------------------------------------

    gpu_indirect_draw_buffer_.Resize(static_cast<std::size_t>(cluster_count));

    // Synchronize previous accesses before reusing storage.
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

    // --------------------------------------------------------
    // 2. Compute pass.
    // --------------------------------------------------------

    compute_shader.Bind();

    compute_shader.SetInt("u_cluster_count", cluster_count);

    compute_shader.SetMat4("u_model", model);

    compute_shader.SetFloat("u_max_scale", max_scale);

    // Input: GPU cluster metadata.
    representation.gpu_mesh.BindClusterMetadata(kClusterBinding);

    // Output: GPU-generated indirect commands.
    gpu_indirect_draw_buffer_.BindAsStorage(kCommandBinding);

    const GLuint workgroup_count =
        (static_cast<GLuint>(cluster_count) + kWorkgroupSize - 1) /
        kWorkgroupSize;

    glDispatchCompute(workgroup_count, 1, 1);

    // --------------------------------------------------------
    // 3. Synchronization.
    // --------------------------------------------------------

    glMemoryBarrier(GL_COMMAND_BARRIER_BIT | GL_SHADER_STORAGE_BARRIER_BIT);

    // --------------------------------------------------------
    // 4. Rendering pass.
    // --------------------------------------------------------

    render_shader.Bind();

    render_shader.SetMat4("u_model", model);

    representation.gpu_mesh.Bind();

    gpu_indirect_draw_buffer_.Bind();

    glMultiDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT, nullptr,
                                cluster_count,
                                sizeof(DrawElementsIndirectCommand));

    gpu_indirect_draw_buffer_.Unbind();

    representation.gpu_mesh.Unbind();

    // --------------------------------------------------------
    // 5. CPU-known statistics.
    // --------------------------------------------------------

    ++statistics.draw_calls;

    statistics.draw_commands += cluster_count;

    ++statistics.compute_dispatches;
    ++statistics.dispatched_instances;
  }

  // ----------------------------------------------------------
  // Finalize asynchronous statistics.
  // ----------------------------------------------------------

  if (collect_statistics) {
    gpu_statistics_readback_.EndWrite();
  }

  // Display the most recently completed GPU statistics.
  statistics.visibility_counts_available =
      settings.collect_gpu_statistics && last_gpu_statistics_.has_value();

  if (statistics.visibility_counts_available) {
    const auto& result = *last_gpu_statistics_;

    statistics.visible_clusters = result.visible_clusters;

    statistics.culled_clusters = result.culled_clusters;

    statistics.rendered_triangles = result.rendered_triangles;

    statistics.total_clusters = result.total_clusters;
  }

  // ----------------------------------------------------------
  // Cleanup.
  // ----------------------------------------------------------

  glBindBufferBase(GL_SHADER_STORAGE_BUFFER, kStatisticsBinding, 0);

  glBindBufferBase(GL_SHADER_STORAGE_BUFFER, kClusterBinding, 0);

  glBindBufferBase(GL_SHADER_STORAGE_BUFFER, kCommandBinding, 0);

  glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

  render_shader.Unbind();
}

void ClusterRenderer::RenderDirect(const RenderContext& context,
                                   RenderStatistics& statistics) {
  if (context.framebuffer_width <= 0 || context.framebuffer_height <= 0) {
    return;
  }

  Shader& shader = shader_library_.Get("cluster");

  const float aspect_ratio = static_cast<float>(context.framebuffer_width) /
                             context.framebuffer_height;

  const glm::mat4 view = context.camera.GetViewMatrix();

  const glm::mat4 projection = context.camera.GetProjectionMatrix(aspect_ratio);

  // Extract the world-space frustum once per frame.
  const Frustum frustum = Frustum::FromMatrix(projection * view);

  const bool enable_culling = context.settings.clustered.frustum_culling;

  shader.Bind();

  shader.SetMat4("u_view", view);
  shader.SetMat4("u_projection", projection);

  UploadLighting(shader, context.scene.lighting());

  glPolygonMode(GL_FRONT_AND_BACK,
                context.settings.wireframe ? GL_LINE : GL_FILL);

  for (const MeshInstance& instance : context.scene.instances()) {
    ++statistics.total_instances;

    if (!context.assets.HasMesh(instance.asset_id)) {
      continue;
    }

    const MeshAsset& asset = context.assets.GetMesh(instance.asset_id);

    statistics.total_triangles += asset.mesh.geometry.nFaces;

    if (!instance.visible || !asset.clustered) {
      continue;
    }

    const ClusteredRepresentation& representation = *asset.clustered;

    const glm::mat4 model = instance.transform.GetMatrix();

    shader.SetMat4("u_model", model);

    representation.gpu_mesh.Bind();

    bool submitted = false;

    const auto& clusters = representation.mesh.clusters;

    for (std::size_t i = 0; i < clusters.size(); ++i) {
      const Cluster& cluster = clusters[i];

      if (cluster.index_count == 0) {
        continue;
      }

      ++statistics.total_clusters;

      // CPU frustum culling.
      if (enable_culling) {
        const BoundingSphere world_sphere =
            cluster.sphere.Transformed(model, instance.transform.scale);

        if (!frustum.Intersects(world_sphere)) {
          ++statistics.culled_clusters;
          continue;
        }
      }

      const glm::vec3 color =
          context.settings.clustered.show_cluster_colors
              ? GetClusterColor(static_cast<std::uint32_t>(i))
              : glm::vec3(0.8f);

      shader.SetVec3("u_base_color", color);

      const std::uintptr_t offset =
          static_cast<std::uintptr_t>(cluster.first_index) *
          sizeof(std::uint32_t);

      glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(cluster.index_count),
                     GL_UNSIGNED_INT, reinterpret_cast<const void*>(offset));

      ++statistics.draw_calls;
      ++statistics.visible_clusters;
      ++statistics.draw_commands;

      statistics.rendered_triangles += cluster.triangle_count();

      submitted = true;
    }

    if (submitted) {
      ++statistics.rendered_instances;
    }

    representation.gpu_mesh.Unbind();
  }

  glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

  shader.Unbind();
}

}  // namespace renderer