#ifndef RENDERER_GRAPHICS_ASYNC_READBACK_BUFFER_H_
#define RENDERER_GRAPHICS_ASYNC_READBACK_BUFFER_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "graphics/buffer.h"

namespace renderer {

class AsyncReadbackBuffer {
public:
  static constexpr std::size_t kSlotCount = 3;

  explicit AsyncReadbackBuffer(std::size_t size);

  ~AsyncReadbackBuffer();

  AsyncReadbackBuffer(const AsyncReadbackBuffer&) = delete;
  AsyncReadbackBuffer& operator=(
      const AsyncReadbackBuffer&) = delete;

  // Acquire an available buffer for GPU writes.
  // Returns false if all slots are busy.
  bool BeginWrite();

  // Bind the current write buffer as an SSBO.
  void BindAsStorage(GLuint binding) const;

  // Insert a fence after GPU writes.
  void EndWrite();

  // Retrieve the oldest completed result without waiting.
  bool TryRead(void* destination);

  // Current write buffer ID.
  GLuint id() const;

  std::size_t size() const {
    return size_;
  }

private:
  struct Slot {
    Buffer buffer;
    GLsync fence = nullptr;
    std::uint64_t sequence = 0;
  };

  std::array<Slot, kSlotCount> slots_;

  std::optional<std::size_t> write_slot_;

  std::size_t size_ = 0;
  std::size_t next_slot_ = 0;

  std::uint64_t next_sequence_ = 0;
};

}  // namespace renderer

#endif  // RENDERER_GRAPHICS_ASYNC_READBACK_BUFFER_H_