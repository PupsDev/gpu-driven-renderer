#ifndef RENDERER_GRAPHICS_BUFFER_H_
#define RENDERER_GRAPHICS_BUFFER_H_

#include <glad/glad.h>

namespace renderer {

class Buffer {
public:
  Buffer();
  ~Buffer();

  Buffer(const Buffer&) = delete;
  Buffer& operator=(const Buffer&) = delete;

  Buffer(Buffer&& other) noexcept;
  Buffer& operator=(Buffer&& other) noexcept;

  void Allocate(GLsizeiptr size, const void* data = nullptr,
                GLenum usage = GL_STATIC_DRAW);

  void SetData(GLintptr offset, GLsizeiptr size, const void* data);

  void Bind(GLenum target) const;
  void BindBase(GLenum target, GLuint index) const;

  GLuint id() const { return id_; }
  GLsizeiptr size() const { return size_; }

private:
  GLuint id_ = 0;
  GLsizeiptr size_ = 0;
};

}  // namespace renderer

#endif  // RENDERER_GRAPHICS_BUFFER_H_