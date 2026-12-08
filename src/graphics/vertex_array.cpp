#include "graphics/vertex_array.h"

#include <utility>

#include "graphics/buffer.h"

namespace renderer {

VertexArray::VertexArray() {
  glCreateVertexArrays(1, &id_);
}

VertexArray::~VertexArray() {
  if (id_ != 0) {
    glDeleteVertexArrays(1, &id_);
  }
}

VertexArray::VertexArray(VertexArray&& other) noexcept
    : id_(std::exchange(other.id_, 0)) {}

VertexArray& VertexArray::operator=(VertexArray&& other) noexcept {
  if (this != &other) {
    if (id_ != 0) {
      glDeleteVertexArrays(1, &id_);
    }

    id_ = std::exchange(other.id_, 0);
  }

  return *this;
}

void VertexArray::SetVertexBuffer(GLuint binding,
                                  const Buffer& buffer,
                                  GLintptr offset,
                                  GLsizei stride) {
  glVertexArrayVertexBuffer(id_, binding, buffer.id(), offset,
                            stride);
}

void VertexArray::SetIndexBuffer(const Buffer& buffer) {
  glVertexArrayElementBuffer(id_, buffer.id());
}

void VertexArray::SetAttribute(GLuint location, GLuint binding,
                               GLint components, GLenum type,
                               GLboolean normalized,
                               GLuint offset) {
  glEnableVertexArrayAttrib(id_, location);

  glVertexArrayAttribFormat(id_, location, components, type,
                            normalized, offset);

  glVertexArrayAttribBinding(id_, location, binding);
}

void VertexArray::SetIntegerAttribute(
    GLuint location, GLuint binding, GLint components,
    GLenum type, GLuint offset) {
  glEnableVertexArrayAttrib(id_, location);

  glVertexArrayAttribIFormat(id_, location, components, type,
                             offset);

  glVertexArrayAttribBinding(id_, location, binding);
}

void VertexArray::Bind() const {
  glBindVertexArray(id_);
}

void VertexArray::Unbind() const {
  glBindVertexArray(0);
}

}  // namespace renderer