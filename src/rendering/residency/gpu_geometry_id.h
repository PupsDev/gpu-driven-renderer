#ifndef RENDERER_RENDERING_RESIDENCY_GPU_GEOMETRY_ID_H_
#define RENDERER_RENDERING_RESIDENCY_GPU_GEOMETRY_ID_H_

#include <cstdint>
#include <limits>

namespace renderer {

using GpuGeometryId = std::uint32_t;

inline constexpr GpuGeometryId kInvalidGpuGeometryId =
    std::numeric_limits<GpuGeometryId>::max();

}  // namespace renderer

#endif