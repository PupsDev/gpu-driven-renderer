#include "geometry/mesh.h"

#include <utility>

namespace renderer {

Mesh::Mesh(Geometry geom) : geometry(std::move(geom)) {}

void Mesh::BuildAdjacency() {
  // adjacency.Build(geometry);
  adjacency.BuildDualGraph(geometry);
}

}  // namespace renderer