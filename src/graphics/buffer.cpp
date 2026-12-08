#include "graphics/buffer.h"

#include <stdexcept>
#include <utility>

namespace renderer {

Buffer::Buffer() {
  glCreateBuffers(1, &id_);
}

Buffer::~Buffer() {
  if (id_ != 0) {
    glDeleteBuffers(1, &id_);
  }
}

Buffer::Buffer(Buffer&& other) noexcept
    : id_(std::exchange(other.id_, 0)),
      size_(std::exchange(other.size_, 0)) {}

Buffer& Buffer::operator=(Buffer&& other) noexcept {
  if (this != &other) {
    if (id_ != 0) {
      glDeleteBuffers(1, &id_);
    }

    id_ = std::exchange(other.id_, 0);
    size_ = std::exchange(other.size_, 0);
  }

  return *this;
}

void Buffer::Allocate(GLsizeiptr size, const void* data,
                      GLenum usage) {
  if (size < 0) {
    throw std::invalid_argument("Invalid buffer size");
  }

  glNamedBufferData(id_, size, data, usage);
  size_ = size;
}

void Buffer::SetData(GLintptr offset, GLsizeiptr size,
                     const void* data) {
  if (offset < 0 || size < 0 || offset > size_ ||
      size > size_ - offset) {
    throw std::out_of_range("Buffer write exceeds allocated size");
      }

  glNamedBufferSubData(id_, offset, size, data);
}

void Buffer::Bind(GLenum target) const {
  glBindBuffer(target, id_);
}

void Buffer::BindBase(GLenum target, GLuint index) const {
  glBindBufferBase(target, index, id_);
}

}  // namespace renderer