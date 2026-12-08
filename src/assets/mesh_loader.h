#ifndef RENDERER_ASSETS_MESH_LOADER_H_
#define RENDERER_ASSETS_MESH_LOADER_H_

#include <filesystem>
#include <string>

#include "geometry/mesh.h"

namespace renderer {

class MeshLoader {
 public:
  static Mesh LoadObj(const std::string& path);
  static Mesh LoadLargeObj(const std::filesystem::path& path);
};

}  // namespace renderer

#endif  // RENDERER_ASSETS_MESH_LOADER_H_