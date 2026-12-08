#ifndef RENDERER_GRAPHICS_STORAGE_BUFFER_H_
#define RENDERER_GRAPHICS_STORAGE_BUFFER_H_

#include <algorithm>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <type_traits>

#include "graphics/buffer.h"

namespace renderer {

template <typename T>
class StorageBuffer {
  static_assert(std::is_trivially_copyable_v<T>);

 public:
  StorageBuffer() = default;

  StorageBuffer(const StorageBuffer&) = delete;
  StorageBuffer& operator=(const StorageBuffer&) = delete;

  // Resize logical storage, preserving capacity when possible.
  // Existing data is not preserved when capacity grows.
  void Resize(std::size_t count) {
    if (count > capacity_) {
      Reserve(count);
    }

    count_ = count;
  }

  // Reserve GPU storage.
  // Reallocation discards existing contents.
  void Reserve(std::size_t capacity) {
    if (capacity <= capacity_) {
      return;
    }

    const std::size_t max_capacity =
        static_cast<std::size_t>(
            std::numeric_limits<GLsizeiptr>::max()) /
        sizeof(T);

    if (capacity > max_capacity) {
      throw std::overflow_error(
          "Storage buffer capacity overflow");
    }

    const std::size_t grown_capacity =
        capacity_ > max_capacity / 2
            ? max_capacity
            : capacity_ * 2;

    const std::size_t new_capacity =
        std::max(capacity, grown_capacity);

    GLint64 max_storage_size = 0;

    glGetInteger64v(
        GL_MAX_SHADER_STORAGE_BLOCK_SIZE,
        &max_storage_size);

    const std::size_t max_storage_capacity =
        static_cast<std::size_t>(max_storage_size) /
        sizeof(T);

    if (capacity > max_storage_capacity) {
      throw std::runtime_error(
          "Storage buffer exceeds maximum SSBO size");
    }

    const std::size_t final_capacity =
        std::min(new_capacity, max_storage_capacity);

    buffer_.Allocate(
        static_cast<GLsizeiptr>(
            final_capacity * sizeof(T)),
        nullptr,
        GL_DYNAMIC_DRAW);

    capacity_ = final_capacity;
  }

  // Upload CPU data.
  void Upload(std::span<const T> data) {
    Resize(data.size());

    if (data.empty()) {
      return;
    }

    glNamedBufferSubData(
        buffer_.id(),
        0,
        static_cast<GLsizeiptr>(data.size_bytes()),
        data.data());
  }

  void Bind(GLuint binding) const {
    glBindBufferBase(
        GL_SHADER_STORAGE_BUFFER,
        binding,
        buffer_.id());
  }

  void Unbind(GLuint binding) const {
    glBindBufferBase(
        GL_SHADER_STORAGE_BUFFER,
        binding,
        0);
  }

  void Clear() {
    count_ = 0;
  }

  [[nodiscard]] GLuint id() const {
    return buffer_.id();
  }

  [[nodiscard]] std::size_t count() const {
    return count_;
  }

  [[nodiscard]] std::size_t capacity() const {
    return capacity_;
  }

  [[nodiscard]] std::size_t size_bytes() const {
    return count_ * sizeof(T);
  }

  [[nodiscard]] std::size_t capacity_bytes() const {
    return capacity_ * sizeof(T);
  }

  [[nodiscard]] bool empty() const {
    return count_ == 0;
  }

  [[nodiscard]] const Buffer& buffer() const {
    return buffer_;
  }

 private:
  Buffer buffer_;

  std::size_t count_ = 0;
  std::size_t capacity_ = 0;
};

}  // namespace renderer

#endif  // RENDERER_GRAPHICS_STORAGE_BUFFER_H_