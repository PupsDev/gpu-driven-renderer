#include "processing/partitioning/mesh_partitioner.h"
#include "rendering/render_settings.h"

namespace renderer {

struct ApplicationSettings {
  RenderSettings rendering;

  PartitionSettings partitioning;
  bool vsync = false;
};

}  // namespace renderer