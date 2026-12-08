#include <algorithm>
#include <array>
#include <glm/glm.hpp>
#include <map>
#include <span>
#include <unordered_set>
#include <vector>
struct Geometry {
  std::vector<glm::vec3> positions;
  std::vector<int> faces;

  int nVertices;

  int nFaces;

  int& F(int f, int j) { return faces[3 * f + j]; }

  const int& F(int f, int j) const { return faces[3 * f + j]; }

  std::span<int> F(int f) { return {faces.data() + 3 * f, 3}; }

  std::span<const int> F(int f) const { return {faces.data() + 3 * f, 3}; }

  [[nodiscard]] std::vector<std::array<int, 3>> getFaces() const {
    std::vector<std::array<int, 3>> triangles(nFaces);

    for (int fID = 0; fID < nFaces; ++fID)
      triangles[fID] = {F(fID, 0), F(fID, 1), F(fID, 2)};

    return triangles;
  }
  void clear() {
    positions.clear();
    faces.clear();
  }
};
struct Adjacency {
  // adjacency
  std::vector<std::vector<int>> vertexFaceNeighbors;
  std::vector<std::unordered_set<int>> vertexNeighbors;
  std::vector<std::vector<int>> dual_graph;
  void clear() {
    vertexFaceNeighbors.clear();
    vertexNeighbors.clear();
    dual_graph.clear();
  }
  void Build(const Geometry& geometry) {
    clear();

    const int nv = geometry.nVertices;
    const int nf = geometry.nFaces;

    vertexFaceNeighbors.resize(nv);
    vertexNeighbors.resize(nv);
    dual_graph.resize(nf);

    std::map<std::pair<int, int>, std::vector<int>> edgeToFaces;

    for (int f = 0; f < nf; ++f) {
      for (int j = 0; j < 3; ++j) {
        int v0 = geometry.F(f, j);
        int v1 = geometry.F(f, (j + 1) % 3);

        vertexFaceNeighbors[v0].push_back(f);

        vertexNeighbors[v0].insert(v1);
        vertexNeighbors[v1].insert(v0);

        auto edge = std::minmax(v0, v1);
        edgeToFaces[edge].push_back(f);
      }
    }

    // Face adjacency.
    // Supports multiple faces sharing an edge.
    for (const auto& [edge, faces] : edgeToFaces) {
      for (int i = 0; i < static_cast<int>(faces.size()); ++i) {
        for (int j = i + 1; j < static_cast<int>(faces.size()); ++j) {
          int f0 = faces[i];
          int f1 = faces[j];

          dual_graph[f0].push_back(f1);
          dual_graph[f1].push_back(f0);
        }
      }
    }
  }
};
struct Attribute {
  glm::vec2 uv{};
  glm::vec3 normal{};
};
struct Image {
  Image() {}
  Image(unsigned char* data, int width, int height, int channels)
      : data(std::move(data)),
        width(width),
        height(height),
        channels(channels) {
    colors.reserve(width * height);
    for (int i = 0; i < width * height; ++i) {
      int offset = channels * i;

      float r = data[offset] / 255.f;
      float g = data[offset + 1] / 255.f;
      float b = data[offset + 2] / 255.f;

      colors.emplace_back(r, g, b);
    }
  }
  std::vector<glm::vec3> colors;
  unsigned char* data;
  size_t width, height, channels;
};
struct Material {
  Image image;
  bool active = false;
};
struct Attributes {
  Material material;
  // Per vertex
  std::vector<Attribute> vertexAttributes;

  // Per face corner (3 entries per triangle)
  std::vector<Attribute> corner_attributes;
};
