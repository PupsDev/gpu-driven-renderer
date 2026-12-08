#include "rendering/conventional/gpu_mesh.h"

#include <limits>
#include <stdexcept>
#include <vector>

#include "geometry/mesh.h"

namespace renderer {

GpuMesh::GpuMesh(const Mesh& mesh) {
  const Geometry& geometry = mesh.geometry;

  if (geometry.faces.size() >
      static_cast<std::size_t>(
          std::numeric_limits<GLsizei>::max())) {
    throw std::runtime_error("Mesh index count is too large");
          }

  std::vector<GLuint> indices;
  indices.reserve(geometry.faces.size());

  for (int index : geometry.faces) {
    if (index < 0 ||
        static_cast<std::size_t>(index) >=
            geometry.positions.size()) {
      throw std::runtime_error("Invalid mesh vertex index");
            }

    indices.push_back(static_cast<GLuint>(index));
  }

  index_count_ = static_cast<GLsizei>(indices.size());

  vertex_buffer_.Allocate(
      geometry.positions.size() * sizeof(glm::vec3),
      geometry.positions.data());

  index_buffer_.Allocate(
      indices.size() * sizeof(GLuint), indices.data());

  vertex_array_.SetVertexBuffer(
      0, vertex_buffer_, 0, sizeof(glm::vec3));

  vertex_array_.SetAttribute(
      0, 0, 3, GL_FLOAT, GL_FALSE, 0);

  vertex_array_.SetIndexBuffer(index_buffer_);
}

void GpuMesh::Bind() const {
  vertex_array_.Bind();
}

}  // namespace renderer