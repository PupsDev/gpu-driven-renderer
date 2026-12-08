#ifndef RENDERER_RENDERING_GEOMETRY_GEOMETRY_ALLOCATION_H_
#define RENDERER_RENDERING_GEOMETRY_GEOMETRY_ALLOCATION_H_

#include <cstdint>

#include "graphics/allocators/allocation.h"

namespace renderer {

struct GeometryAllocation {
  Allocation vertices;
  Allocation indices;
  Allocation clustered_indices;
  Allocation clusters;

  std::uint32_t vertex_count = 0;
  std::uint32_t index_count = 0;
  std::uint32_t clustered_index_count = 0;
  std::uint32_t cluster_count = 0;

  [[nodiscard]] bool HasGeometry() const {
    return vertices.IsValid() && indices.IsValid();
  }

  [[nodiscard]] bool HasClusters() const {
    return clustered_indices.IsValid() &&
           clusters.IsValid();
  }

  [[nodiscard]] std::size_t GetMemorySize() const {
    return vertices.size +
           indices.size +
           clustered_indices.size +
           clusters.size;
  }
};

}  // namespace renderer

#endif