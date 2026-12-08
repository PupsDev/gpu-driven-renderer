#ifndef RENDERER_GRAPHICS_VERTEX_ARRAY_H_
#define RENDERER_GRAPHICS_VERTEX_ARRAY_H_

#include <glad/glad.h>

namespace renderer {

class Buffer;

class VertexArray {
public:
  VertexArray();
  ~VertexArray();

  VertexArray(const VertexArray&) = delete;
  VertexArray& operator=(const VertexArray&) = delete;

  VertexArray(VertexArray&& other) noexcept;
  VertexArray& operator=(VertexArray&& other) noexcept;

  void SetVertexBuffer(GLuint binding, const Buffer& buffer,
                       GLintptr offset, GLsizei stride);

  void SetIndexBuffer(const Buffer& buffer);

  void SetAttribute(GLuint location, GLuint binding,
                    GLint components, GLenum type,
                    GLboolean normalized, GLuint offset);

  void SetIntegerAttribute(GLuint location, GLuint binding,
                           GLint components, GLenum type,
                           GLuint offset);

  void Bind() const;
  void Unbind() const;

  GLuint id() const { return id_; }

private:
  GLuint id_ = 0;
};

}  // namespace renderer

#endif  // RENDERER_GRAPHICS_VERTEX_ARRAY_H_