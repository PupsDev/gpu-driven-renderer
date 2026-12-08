#ifndef RENDERER_GRAPHICS_INDIRECT_DRAW_BUFFER_H_
#define RENDERER_GRAPHICS_INDIRECT_DRAW_BUFFER_H_

#include <cstddef>
#include <cstdint>
#include <span>

#include "graphics/buffer.h"

namespace renderer {

struct DrawElementsIndirectCommand {
  std::uint32_t count = 0;
  std::uint32_t instance_count = 1;
  std::uint32_t first_index = 0;
  std::int32_t base_vertex = 0;
  std::uint32_t base_instance = 0;
};

static_assert(sizeof(DrawElementsIndirectCommand) == 20);

class IndirectDrawBuffer {
 public:
  IndirectDrawBuffer() = default;

  // CPU-generated commands.
  void Upload(std::span<const DrawElementsIndirectCommand> commands);

  // Allocate storage for CPU or GPU-generated commands.
  void Resize(std::size_t command_count);

  // Bind as an indirect draw buffer.
  void Bind() const;
  void Unbind() const;

  // Bind as a shader storage buffer.
  void BindAsStorage(GLuint binding) const;

  GLuint id() const { return buffer_.id(); }

  GLsizei command_count() const { return command_count_; }

  std::size_t capacity() const { return capacity_; }

 private:
  Buffer buffer_;

  std::size_t capacity_ = 0;
  GLsizei command_count_ = 0;
};

}  // namespace renderer

#endif  // RENDERER_GRAPHICS_INDIRECT_DRAW_BUFFER_H_