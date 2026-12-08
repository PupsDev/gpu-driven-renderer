#include "graphics/indirect_draw_buffer.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace renderer {

void IndirectDrawBuffer::Resize(std::size_t command_count) {
  constexpr std::size_t kMaxCommands =
      static_cast<std::size_t>(
          std::numeric_limits<GLsizei>::max());

  if (command_count > kMaxCommands) {
    throw std::runtime_error(
        "Too many indirect draw commands");
  }

  if (command_count > capacity_) {
    const std::size_t new_capacity = std::max(
        command_count,
        std::min(capacity_ * 2, kMaxCommands));

    buffer_.Allocate(
        new_capacity * sizeof(DrawElementsIndirectCommand),
        nullptr,
        GL_DYNAMIC_DRAW);

    capacity_ = new_capacity;
  }

  command_count_ = static_cast<GLsizei>(command_count);
}

void IndirectDrawBuffer::Upload(
    std::span<const DrawElementsIndirectCommand> commands) {
  Resize(commands.size());

  if (commands.empty()) {
    return;
  }

  glNamedBufferSubData(
      buffer_.id(),
      0,
      commands.size_bytes(),
      commands.data());
}

void IndirectDrawBuffer::Bind() const {
  glBindBuffer(GL_DRAW_INDIRECT_BUFFER, buffer_.id());
}

void IndirectDrawBuffer::Unbind() const {
  glBindBuffer(GL_DRAW_INDIRECT_BUFFER, 0);
}

void IndirectDrawBuffer::BindAsStorage(GLuint binding) const {
  glBindBufferBase(
      GL_SHADER_STORAGE_BUFFER,
      binding,
      buffer_.id());
}

}  // namespace renderer