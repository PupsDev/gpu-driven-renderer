#ifndef RENDERER_GRAPHICS_GPU_CLUSTERED_MESH_H_
#define RENDERER_GRAPHICS_GPU_CLUSTERED_MESH_H_

#include "graphics/buffer.h"
#include "graphics/vertex_array.h"

namespace renderer {

class Mesh;
struct ClusteredMesh;

class GpuClusteredMesh {
 public:
  GpuClusteredMesh(const Mesh& mesh, const ClusteredMesh& clustered_mesh);

  ~GpuClusteredMesh() = default;

  GpuClusteredMesh(const GpuClusteredMesh&) = delete;
  GpuClusteredMesh& operator=(const GpuClusteredMesh&) = delete;

  GpuClusteredMesh(GpuClusteredMesh&&) noexcept = default;
  GpuClusteredMesh& operator=(GpuClusteredMesh&&) noexcept = default;

  void Bind() const;
  void Unbind() const;
  void BindClusterMetadata(GLuint binding) const;

  GLsizei index_count() const { return index_count_; }
  GLsizei cluster_count() const { return cluster_count_; }

 private:
  Buffer vertex_buffer_;
  Buffer index_buffer_;
  Buffer cluster_buffer_;

  VertexArray vertex_array_;

  GLsizei index_count_ = 0;
  GLsizei cluster_count_ = 0;
};

}  // namespace renderer

#endif  // RENDERER_GRAPHICS_GPU_CLUSTERED_MESH_H_