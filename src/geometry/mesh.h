#ifndef RENDERER_GEOMETRY_MESH_H_
#define RENDERER_GEOMETRY_MESH_H_
#include "geometry.h"


namespace renderer {

class Mesh {
public:
  Mesh() = default;

  explicit Mesh(Geometry geom);

  void BuildAdjacency();

  Geometry geometry;
  Adjacency adjacency;
  Attributes attributes;
};

}  // namespace renderer

#endif  // RENDERER_GEOMETRY_MESH_H_