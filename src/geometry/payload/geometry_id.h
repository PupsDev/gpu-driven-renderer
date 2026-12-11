#ifndef RENDERER_GEOMETRY_PAYLOAD_GEOMETRY_ID_H_
#define RENDERER_GEOMETRY_PAYLOAD_GEOMETRY_ID_H_

#include <cstdint>

namespace renderer {

using GeometryId = std::uint64_t;

inline constexpr GeometryId kInvalidGeometryId = 0;

}  // namespace renderer

#endif