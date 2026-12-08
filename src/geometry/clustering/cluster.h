#ifndef RENDERER_GEOMETRY_CLUSTERING_CLUSTER_H_
#define RENDERER_GEOMETRY_CLUSTERING_CLUSTER_H_

#include <cstdint>

#include "geometry/bounding_box.h"
#include "geometry/bounding_sphere.h"

namespace renderer {

struct Cluster {
  std::uint32_t first_index = 0;
  std::uint32_t index_count = 0;

  BoundingBox bounds;
  BoundingSphere sphere;

  std::uint32_t triangle_count() const { return index_count / 3; }
};

}  // namespace renderer

#endif  // RENDERER_GEOMETRY_CLUSTERING_CLUSTER_H_