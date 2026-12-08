#include "graphics/async_readback_buffer.h"

#include <limits>
#include <stdexcept>

namespace renderer {

AsyncReadbackBuffer::AsyncReadbackBuffer(std::size_t size)
    : size_(size) {
  if (size_ == 0) {
    throw std::invalid_argument(
        "Readback buffer size must be greater than zero");
  }

  for (Slot& slot : slots_) {
    slot.buffer.Allocate(
        size_,
        nullptr,
        GL_DYNAMIC_READ);
  }
}

AsyncReadbackBuffer::~AsyncReadbackBuffer() {
  for (Slot& slot : slots_) {
    if (slot.fence != nullptr) {
      glDeleteSync(slot.fence);
      slot.fence = nullptr;
    }
  }
}

bool AsyncReadbackBuffer::BeginWrite() {
  if (write_slot_.has_value()) {
    throw std::logic_error(
        "A readback write operation is already active");
  }

  for (std::size_t i = 0; i < kSlotCount; ++i) {
    const std::size_t index =
        (next_slot_ + i) % kSlotCount;

    Slot& slot = slots_[index];

    // This slot still contains a pending result.
    if (slot.fence != nullptr) {
      continue;
    }

    write_slot_ = index;

    next_slot_ = (index + 1) % kSlotCount;

    return true;
  }

  // All slots contain pending results.
  return false;
}

void AsyncReadbackBuffer::BindAsStorage(
    GLuint binding) const {
  glBindBufferBase(
      GL_SHADER_STORAGE_BUFFER,
      binding,
      id());
}

GLuint AsyncReadbackBuffer::id() const {
  if (!write_slot_.has_value()) {
    throw std::logic_error(
        "No active readback write slot");
  }

  return slots_[*write_slot_].buffer.id();
}

void AsyncReadbackBuffer::EndWrite() {
  if (!write_slot_.has_value()) {
    throw std::logic_error(
        "No active readback write operation");
  }

  Slot& slot = slots_[*write_slot_];

  // Make shader writes visible to subsequent buffer reads.
  glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);

  slot.fence = glFenceSync(
      GL_SYNC_GPU_COMMANDS_COMPLETE,
      0);

  if (slot.fence == nullptr) {
    throw std::runtime_error(
        "Failed to create readback fence");
  }

  slot.sequence = next_sequence_++;

  write_slot_.reset();
}

bool AsyncReadbackBuffer::TryRead(void* destination) {
  if (destination == nullptr) {
    throw std::invalid_argument(
        "Invalid readback destination");
  }

  Slot* oldest = nullptr;

  // Find the oldest pending result.
  for (Slot& slot : slots_) {
    if (slot.fence == nullptr) {
      continue;
    }

    if (oldest == nullptr ||
        slot.sequence < oldest->sequence) {
      oldest = &slot;
    }
  }

  if (oldest == nullptr) {
    return false;
  }

  // Poll without waiting.
  const GLenum result =
      glClientWaitSync(oldest->fence, 0, 0);

  if (result == GL_TIMEOUT_EXPIRED) {
    return false;
  }

  if (result == GL_WAIT_FAILED) {
    throw std::runtime_error(
        "Failed to poll readback fence");
  }

  // GPU writes have completed.
  glGetNamedBufferSubData(
      oldest->buffer.id(),
      0,
      size_,
      destination);

  glDeleteSync(oldest->fence);

  oldest->fence = nullptr;

  return true;
}

}  // namespace renderer