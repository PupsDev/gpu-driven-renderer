#include "assets/mesh_loader.h"

#include <filesystem>
#include <stdexcept>
#include <utility>

#include "assets/readers/obj_reader.h"
#define TINYOBJLOADER_DISABLE_FAST_FLOAT
#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>

namespace renderer {

Mesh MeshLoader::LoadObj(const std::string& path) {
  tinyobj::ObjReaderConfig config;
  config.triangulate = true;

  tinyobj::ObjReader reader;

  if (!reader.ParseFromFile(path, config)) {
    throw std::runtime_error(
        "Failed to load OBJ: " + std::filesystem::absolute(path).string() +
        "\n" + reader.Error());
  }

  const auto& attrib = reader.GetAttrib();
  const auto& shapes = reader.GetShapes();

  Mesh mesh;

  // Load vertex positions.
  mesh.geometry.positions.reserve(attrib.vertices.size() / 3);

  for (std::size_t i = 0; i < attrib.vertices.size(); i += 3) {
    mesh.geometry.positions.emplace_back(
        attrib.vertices[i], attrib.vertices[i + 1], attrib.vertices[i + 2]);
  }

  // Count triangle corners.
  std::size_t corner_count = 0;

  for (const auto& shape : shapes) {
    corner_count += shape.mesh.indices.size();
  }

  mesh.geometry.faces.reserve(corner_count);
  mesh.attributes.corner_attributes.reserve(corner_count);

  // Load triangles and per-corner attributes.
  for (const auto& shape : shapes) {
    for (const auto& index : shape.mesh.indices) {
      if (index.vertex_index < 0 ||
          static_cast<std::size_t>(index.vertex_index) >=
              mesh.geometry.positions.size()) {
        throw std::runtime_error("Invalid vertex index in OBJ: " + path);
      }

      mesh.geometry.faces.push_back(index.vertex_index);

      Attribute attribute;

      // Texture coordinates.
      if (index.texcoord_index >= 0) {
        const std::size_t offset =
            2 * static_cast<std::size_t>(index.texcoord_index);

        if (offset + 1 >= attrib.texcoords.size()) {
          throw std::runtime_error("Invalid texture coordinate index: " + path);
        }

        attribute.uv =
            glm::vec2(attrib.texcoords[offset], attrib.texcoords[offset + 1]);
      }

      // Normal.
      if (index.normal_index >= 0) {
        const std::size_t offset =
            3 * static_cast<std::size_t>(index.normal_index);

        if (offset + 2 >= attrib.normals.size()) {
          throw std::runtime_error("Invalid normal index: " + path);
        }

        attribute.normal =
            glm::vec3(attrib.normals[offset], attrib.normals[offset + 1],
                      attrib.normals[offset + 2]);
      }

      mesh.attributes.corner_attributes.push_back(attribute);
    }
  }

  if (mesh.geometry.positions.empty() || mesh.geometry.faces.empty()) {
    throw std::runtime_error("Empty mesh: " + path);
  }

  if (mesh.geometry.faces.size() % 3 != 0) {
    throw std::runtime_error("Invalid triangle mesh: " + path);
  }

  mesh.geometry.nFaces = mesh.geometry.faces.size() / 3;
  mesh.geometry.nVertices = mesh.geometry.positions.size();

  return mesh;
}
Mesh MeshLoader::LoadLargeObj(const std::filesystem::path& path) {
  ObjReaderSettings settings;

  settings.preallocate = true;
  settings.triangulate = false;
  settings.mode = ObjImportMode::kMerged;

  ObjImportResult result = ObjReader::Read(path, settings);

  return std::move(result.objects.front().mesh);
}
}  // namespace renderer