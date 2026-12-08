#ifndef RENDERER_RENDERING_GEOMETRY_GEOMETRY_HANDLE_H_
#define RENDERER_RENDERING_GEOMETRY_GEOMETRY_HANDLE_H_

#include <cstdint>

namespace renderer {

using GeometryHandle = std::uint64_t;

inline constexpr GeometryHandle kInvalidGeometryHandle = 0;

}  // namespace renderer

#endif