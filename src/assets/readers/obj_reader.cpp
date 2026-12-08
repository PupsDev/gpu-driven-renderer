#include "assets/readers/obj_reader.h"

#include <charconv>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace renderer {

namespace {

constexpr std::size_t kMaxCount =
    static_cast<std::size_t>(
        std::numeric_limits<int>::max());

constexpr std::size_t kBufferSize = 4 * 1024 * 1024;

// ============================================================
// Internal data structures
// ============================================================

struct ObjCounts {
  std::size_t vertices = 0;
  std::vector<std::size_t> object_indices{0};
};

struct RawObjObject {
  std::string name;
  std::vector<int> indices;
};

struct RawObjScene {
  std::vector<glm::vec3> positions;
  std::vector<RawObjObject> objects;
};

// ============================================================
// String parsing
// ============================================================

bool IsWhitespace(char c) {
  return c == ' ' || c == '\t' ||
         c == '\r' || c == '\n';
}

void TrimLeft(std::string_view& text) {
  while (!text.empty() && IsWhitespace(text.front())) {
    text.remove_prefix(1);
  }
}

void TrimRight(std::string_view& text) {
  while (!text.empty() && IsWhitespace(text.back())) {
    text.remove_suffix(1);
  }
}

std::string_view NextToken(std::string_view& text) {
  TrimLeft(text);

  if (text.empty() || text.front() == '#') {
    return {};
  }

  std::size_t length = 0;

  while (length < text.size() &&
         !IsWhitespace(text[length]) &&
         text[length] != '#') {
    ++length;
  }

  const std::string_view token =
      text.substr(0, length);

  text.remove_prefix(length);

  return token;
}

std::string ParseObjectName(std::string_view text) {
  const auto comment = text.find('#');

  if (comment != std::string_view::npos) {
    text = text.substr(0, comment);
  }

  TrimLeft(text);
  TrimRight(text);

  if (text.empty()) {
    return "Unnamed";
  }

  return std::string(text);
}

void RemoveByteOrderMark(std::string_view& text) {
  if (text.starts_with("\xEF\xBB\xBF")) {
    text.remove_prefix(3);
  }
}

// ============================================================
// Error handling
// ============================================================

[[noreturn]] void ParseError(
    std::uint64_t line,
    std::string_view message) {
  throw std::runtime_error(
      "OBJ line " +
      std::to_string(line) +
      ": " +
      std::string(message));
}

// ============================================================
// Numeric parsing
// ============================================================

float ParseFloat(
    std::string_view token,
    std::uint64_t line) {
  if (!token.empty() && token.front() == '+') {
    token.remove_prefix(1);
  }

  if (token.empty()) {
    ParseError(line, "Missing floating-point value");
  }

  float value = 0.0f;

  const auto result = std::from_chars(
      token.data(),
      token.data() + token.size(),
      value,
      std::chars_format::general);

  if (result.ec != std::errc{} ||
      result.ptr != token.data() + token.size() ||
      !std::isfinite(value)) {
    ParseError(line, "Invalid floating-point value");
  }

  return value;
}

int ParseVertexIndex(
    std::string_view token,
    std::size_t current_vertex_count,
    std::size_t total_vertex_count,
    std::uint64_t line) {
  // Extract the position index from:
  //
  // v
  // v/vt
  // v//vn
  // v/vt/vn

  const auto slash = token.find('/');
  token = token.substr(0, slash);

  if (!token.empty() && token.front() == '+') {
    token.remove_prefix(1);
  }

  if (token.empty()) {
    ParseError(line, "Missing vertex index");
  }

  std::int64_t index = 0;

  const auto result = std::from_chars(
      token.data(),
      token.data() + token.size(),
      index);

  if (result.ec != std::errc{} ||
      result.ptr != token.data() + token.size() ||
      index == 0) {
    ParseError(line, "Invalid vertex index");
  }

  if (index > 0) {
    // Positive indices are global and one-based.
    --index;

    if (index >=
        static_cast<std::int64_t>(total_vertex_count)) {
      ParseError(line, "Vertex index out of range");
    }
  } else {
    // Negative indices are relative to the number
    // of vertices defined at this point in the file.
    index += static_cast<std::int64_t>(
        current_vertex_count);

    if (index < 0 ||
        index >= static_cast<std::int64_t>(
                     current_vertex_count)) {
      ParseError(line, "Relative vertex index out of range");
    }
  }

  return static_cast<int>(index);
}

// ============================================================
// Geometry validation
// ============================================================

void ValidateFace(
    std::size_t corners,
    const ObjReaderSettings& settings,
    std::uint64_t line) {
  if (corners < 3) {
    ParseError(line, "Face has fewer than three vertices");
  }

  if (corners != 3 && !settings.triangulate) {
    ParseError(
        line,
        "Non-triangular face encountered");
  }
}

void ValidateIndexCapacity(
    std::size_t current_indices,
    std::size_t corners,
    std::uint64_t line) {
  const std::size_t triangles = corners - 2;

  if (current_indices > kMaxCount ||
      triangles > (kMaxCount - current_indices) / 3) {
    ParseError(line, "Too many indices in object");
  }
}

void FinalizeGeometry(Geometry& geometry) {
  if (geometry.positions.size() > kMaxCount ||
      geometry.faces.size() > kMaxCount) {
    throw std::runtime_error(
        "Geometry exceeds supported integer range");
  }

  if (geometry.faces.size() % 3 != 0) {
    throw std::runtime_error(
        "Invalid triangle index buffer");
  }

  geometry.nVertices =
      static_cast<int>(geometry.positions.size());

  geometry.nFaces =
      static_cast<int>(geometry.faces.size() / 3);
}

// ============================================================
// First pass: count vertices and object indices
// ============================================================

ObjCounts CountGeometry(
    std::ifstream& file,
    const ObjReaderSettings& settings) {
  ObjCounts counts;

  std::string line;
  line.reserve(1024);

  std::uint64_t line_number = 0;

  while (std::getline(file, line)) {
    ++line_number;

    std::string_view text(line);

    if (line_number == 1) {
      RemoveByteOrderMark(text);
    }

    const auto type = NextToken(text);

    if (type == "v") {
      if (counts.vertices >= kMaxCount) {
        ParseError(line_number, "Too many vertices");
      }

      ++counts.vertices;

    } else if (type == "o") {
      if (settings.mode == ObjImportMode::kSeparateObjects) {
        counts.object_indices.push_back(0);
      }

    } else if (type == "f") {
      std::size_t corners = 0;

      while (!NextToken(text).empty()) {
        ++corners;
      }

      ValidateFace(
          corners, settings, line_number);

      std::size_t& index_count =
          counts.object_indices.back();

      ValidateIndexCapacity(
          index_count, corners, line_number);

      index_count += (corners - 2) * 3;
    }
  }

  if (file.bad() || !file.eof()) {
    throw std::runtime_error(
        "OBJ counting pass failed");
  }

  return counts;
}

// ============================================================
// Second pass: parse global geometry
// ============================================================

RawObjScene ParseGeometry(
    std::ifstream& file,
    const ObjReaderSettings& settings,
    const ObjCounts& counts,
    const std::string& default_name) {
  RawObjScene scene;

  if (settings.preallocate) {
    scene.positions.reserve(counts.vertices);
    scene.objects.reserve(
        counts.object_indices.size());
  }

  // Faces may appear before the first object declaration.
  scene.objects.push_back({default_name, {}});

  if (settings.preallocate) {
    scene.objects.back().indices.reserve(
        counts.object_indices[0]);
  }

  std::string line;
  line.reserve(1024);

  std::vector<int> polygon;
  polygon.reserve(16);

  std::uint64_t line_number = 0;

  while (std::getline(file, line)) {
    ++line_number;

    std::string_view text(line);

    if (line_number == 1) {
      RemoveByteOrderMark(text);
    }

    const auto type = NextToken(text);

    // --------------------------------------------------------
    // Vertex position
    // --------------------------------------------------------

    if (type == "v") {
      if (scene.positions.size() >= kMaxCount) {
        ParseError(line_number, "Too many vertices");
      }

      const float x =
          ParseFloat(NextToken(text), line_number);

      const float y =
          ParseFloat(NextToken(text), line_number);

      const float z =
          ParseFloat(NextToken(text), line_number);

      scene.positions.emplace_back(x, y, z);
    }

    // --------------------------------------------------------
    // Object declaration
    // --------------------------------------------------------

    else if (type == "o") {
      if (settings.mode == ObjImportMode::kSeparateObjects) {
        scene.objects.push_back({
            ParseObjectName(text), {}
        });

        if (settings.preallocate) {
          const std::size_t object_id =
              scene.objects.size() - 1;

          if (object_id >= counts.object_indices.size()) {
            ParseError(
                line_number,
                "Object count changed between passes");
          }

          scene.objects.back().indices.reserve(
              counts.object_indices[object_id]);
        }
      }
    }

    // --------------------------------------------------------
    // Polygon face
    // --------------------------------------------------------

    else if (type == "f") {
      polygon.clear();

      while (true) {
        const auto token = NextToken(text);

        if (token.empty()) {
          break;
        }

        polygon.push_back(
            ParseVertexIndex(
                token,
                scene.positions.size(),
                settings.preallocate
                    ? counts.vertices
                    : kMaxCount,
                line_number));
      }

      ValidateFace(
          polygon.size(), settings, line_number);

      auto& indices =
          scene.objects.back().indices;

      ValidateIndexCapacity(
          indices.size(),
          polygon.size(),
          line_number);

      // Triangles are inserted directly.
      if (polygon.size() == 3) {
        indices.push_back(polygon[0]);
        indices.push_back(polygon[1]);
        indices.push_back(polygon[2]);
      } else {
        // Optional fan triangulation.
        for (std::size_t i = 1;
             i + 1 < polygon.size(); ++i) {
          indices.push_back(polygon[0]);
          indices.push_back(polygon[i]);
          indices.push_back(polygon[i + 1]);
        }
      }
    }

    // Ignore:
    // vt, vn, g, s, mtllib, usemtl, etc.
  }

  if (file.bad() || !file.eof()) {
    throw std::runtime_error(
        "OBJ parsing pass failed");
  }

  if (scene.positions.empty()) {
    throw std::runtime_error(
        "OBJ contains no vertex positions");
  }

  if (settings.preallocate) {
    if (scene.positions.size() != counts.vertices ||
        scene.objects.size() != counts.object_indices.size()) {
      throw std::runtime_error(
          "OBJ geometry changed between parsing passes");
    }
  }

  // Final validation, including forward references.
  std::size_t object_id = 0;

  for (const RawObjObject& object : scene.objects) {
    if (settings.preallocate &&
        object.indices.size() !=
            counts.object_indices[object_id]) {
      throw std::runtime_error(
          "OBJ index count changed between passes");
    }

    for (int index : object.indices) {
      if (index < 0 ||
          static_cast<std::size_t>(index) >=
              scene.positions.size()) {
        throw std::runtime_error(
            "Vertex index out of range in object: " +
            object.name);
      }
    }

    ++object_id;
  }

  return scene;
}

// ============================================================
// Merged import
// ============================================================

ObjImportResult ExtractMerged(
    RawObjScene&& scene) {
  ObjImportResult result;

  ObjObject object;

  object.name =
      std::move(scene.objects.front().name);

  Geometry& geometry = object.mesh.geometry;

  // Transfer ownership without copying.
  geometry.positions =
      std::move(scene.positions);

  geometry.faces =
      std::move(scene.objects.front().indices);

  FinalizeGeometry(geometry);

  if (geometry.faces.empty()) {
    throw std::runtime_error(
        "OBJ contains no triangle faces");
  }

  result.objects.push_back(std::move(object));

  return result;
}

// ============================================================
// Separate object import
// ============================================================

ObjImportResult ExtractObjects(
    RawObjScene&& scene) {
  ObjImportResult result;

  result.objects.reserve(scene.objects.size());

  // Global vertex ID -> local vertex ID.
  std::vector<int> remap(
      scene.positions.size(), -1);

  // Global IDs referenced by the current object.
  std::vector<int> touched;

  for (RawObjObject& raw_object : scene.objects) {
    // Ignore empty object declarations.
    if (raw_object.indices.empty()) {
      continue;
    }

    ObjObject object;
    object.name = std::move(raw_object.name);

    Geometry& geometry = object.mesh.geometry;

    touched.clear();

    // --------------------------------------------------------
    // 1. Identify unique vertices
    // --------------------------------------------------------

    for (int global_index : raw_object.indices) {
      int& local_index = remap[global_index];

      if (local_index != -1) {
        continue;
      }

      local_index = static_cast<int>(touched.size());

      touched.push_back(global_index);
    }

    // --------------------------------------------------------
    // 2. Allocate exact geometry capacity
    // --------------------------------------------------------

    geometry.positions.resize(touched.size());

    // --------------------------------------------------------
    // 3. Copy referenced vertex positions
    // --------------------------------------------------------

    for (std::size_t i = 0; i < touched.size(); ++i) {
      geometry.positions[i] =
          scene.positions[touched[i]];
    }

    // --------------------------------------------------------
    // 4. Remap indices in place
    // --------------------------------------------------------

    for (int& index : raw_object.indices) {
      index = remap[index];
    }

    // Transfer the remapped index buffer.
    geometry.faces = std::move(raw_object.indices);

    // --------------------------------------------------------
    // 5. Reset only the used remapping entries
    // --------------------------------------------------------

    for (int global_index : touched) {
      remap[global_index] = -1;
    }

    FinalizeGeometry(geometry);

    result.objects.push_back(std::move(object));
  }

  if (result.objects.empty()) {
    throw std::runtime_error(
        "OBJ contains no triangle meshes");
  }

  return result;
}

}  // namespace

// ============================================================
// Public interface
// ============================================================

ObjImportResult ObjReader::Read(
    const std::filesystem::path& path,
    const ObjReaderSettings& settings) {
  // The buffer must outlive the file stream.
  std::vector<char> buffer(kBufferSize);

  std::ifstream file;

  file.rdbuf()->pubsetbuf(
      buffer.data(),
      static_cast<std::streamsize>(buffer.size()));

  file.open(path, std::ios::binary);

  if (!file.is_open()) {
    throw std::runtime_error(
        "Cannot open OBJ file: " + path.string());
  }

  ObjCounts counts;

  // Optional counting pass.
  if (settings.preallocate) {
    counts = CountGeometry(file, settings);

    file.clear();
    file.seekg(0, std::ios::beg);

    if (!file) {
      throw std::runtime_error(
          "Cannot rewind OBJ file: " + path.string());
    }
  }

  RawObjScene scene = ParseGeometry(
      file,
      settings,
      counts,
      path.stem().string());

  if (settings.mode == ObjImportMode::kMerged) {
    return ExtractMerged(std::move(scene));
  }

  return ExtractObjects(std::move(scene));
}

}  // namespace renderer