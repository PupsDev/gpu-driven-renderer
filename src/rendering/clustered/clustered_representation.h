#ifndef RENDERER_RENDERING_CLUSTERED_REPRESENTATION_H_
#define RENDERER_RENDERING_CLUSTERED_REPRESENTATION_H_

#include <utility>

#include "geometry/clustering/clustered_mesh.h"
#include "geometry/mesh.h"
#include "rendering/clustered/gpu_clustered_mesh.h"

namespace renderer {

struct ClusteredRepresentation {
  ClusteredRepresentation(const Mesh& source, ClusteredMesh clustered_mesh)
      : mesh(std::move(clustered_mesh)), gpu_mesh(source, mesh) {}

  ClusteredMesh mesh;
  GpuClusteredMesh gpu_mesh;
};

}  // namespace renderer

#endif