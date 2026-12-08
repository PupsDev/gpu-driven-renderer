#ifndef RENDERER_ASSETS_READERS_OBJ_READER_H_
#define RENDERER_ASSETS_READERS_OBJ_READER_H_

#include <filesystem>
#include <string>
#include <vector>

#include "geometry/mesh.h"

namespace renderer {

enum class ObjImportMode { kMerged, kSeparateObjects };

struct ObjReaderSettings {
  bool preallocate = true;
  bool triangulate = false;

  ObjImportMode mode = ObjImportMode::kMerged;
};

struct ObjObject {
  std::string name;
  Mesh mesh;
};

struct ObjImportResult {
  std::vector<ObjObject> objects;
};

class ObjReader {
 public:
  static ObjImportResult Read(const std::filesystem::path& path,
                              const ObjReaderSettings& settings = {});
};

}  // namespace renderer

#endif  // RENDERER_ASSETS_READERS_OBJ_READER_H_