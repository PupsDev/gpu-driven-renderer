#ifndef RENDERER_RENDERING_RESIDENCY_RESIDENCY_ENTRY_H_
#define RENDERER_RENDERING_RESIDENCY_RESIDENCY_ENTRY_H_

#include <cstddef>
#include <cstdint>

#include "rendering/geometry/geometry_handle.h"

namespace renderer {

struct ResidencyEntry {
  GeometryHandle handle = kInvalidGeometryHandle;

  std::size_t size_bytes = 0;

  std::uint64_t last_used_frame = 0;

  bool pinned = false;
};

}  // namespace renderer

#endif