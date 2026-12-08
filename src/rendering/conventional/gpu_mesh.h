#ifndef RENDERER_GRAPHICS_GPU_MESH_H_
#define RENDERER_GRAPHICS_GPU_MESH_H_

#include "graphics/buffer.h"
#include "graphics/vertex_array.h"

namespace renderer {

class Mesh;

class GpuMesh {
public:
  explicit GpuMesh(const Mesh& mesh);

  ~GpuMesh() = default;

  GpuMesh(const GpuMesh&) = delete;
  GpuMesh& operator=(const GpuMesh&) = delete;

  GpuMesh(GpuMesh&&) noexcept = default;
  GpuMesh& operator=(GpuMesh&&) noexcept = default;

  void Bind() const;

  GLsizei index_count() const { return index_count_; }

private:
  Buffer vertex_buffer_;
  Buffer index_buffer_;
  VertexArray vertex_array_;

  GLsizei index_count_ = 0;
};

}  // namespace renderer

#endif  // RENDERER_GRAPHICS_GPU_MESH_H_