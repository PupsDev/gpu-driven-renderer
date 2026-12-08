#include <algorithm>
#include <array>
#include <execution>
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
  void BuildDualGraph(const Geometry& geometry) {
    const int nf = geometry.nFaces;

    dual_graph.clear();
    dual_graph.resize(nf);

    if (nf == 0) {
      return;
    }

    struct EdgeRecord {
      std::uint64_t key;
      int face;
    };

    const auto make_edge_key = [](int a, int b) {
      const auto lo = static_cast<std::uint32_t>(std::min(a, b));

      const auto hi = static_cast<std::uint32_t>(std::max(a, b));

      return (static_cast<std::uint64_t>(lo) << 32) | hi;
    };

    // ----------------------------------------------------------
    // Generate edge records.
    // ----------------------------------------------------------

    std::vector<EdgeRecord> edges(static_cast<std::size_t>(nf) * 3);

    for (int f = 0; f < nf; ++f) {
      const int v0 = geometry.F(f, 0);
      const int v1 = geometry.F(f, 1);
      const int v2 = geometry.F(f, 2);

      const std::size_t offset = static_cast<std::size_t>(f) * 3;

      edges[offset] = {make_edge_key(v0, v1), f};
      edges[offset + 1] = {make_edge_key(v1, v2), f};
      edges[offset + 2] = {make_edge_key(v2, v0), f};
    }

    // ----------------------------------------------------------
    // Parallel sorting.
    // ----------------------------------------------------------

    std::sort(std::execution::par, edges.begin(), edges.end(),
              [](const EdgeRecord& a, const EdgeRecord& b) {
                if (a.key != b.key) {
                  return a.key < b.key;
                }

                return a.face < b.face;
              });

    // Remove zero-length edges and repeated edges from
    // degenerate triangles.
    edges.erase(std::remove_if(edges.begin(), edges.end(),
                               [](const EdgeRecord& edge) {
                                 return (edge.key >> 32) ==
                                        (edge.key & 0xFFFFFFFFull);
                               }),
                edges.end());

    edges.erase(std::unique(edges.begin(), edges.end(),
                            [](const EdgeRecord& a, const EdgeRecord& b) {
                              return a.key == b.key && a.face == b.face;
                            }),
                edges.end());

    // ----------------------------------------------------------
    // Reserve typical manifold connectivity.
    // ----------------------------------------------------------

    for (auto& neighbors : dual_graph) {
      neighbors.reserve(3);
    }

    // ----------------------------------------------------------
    // Construct dual graph.
    // ----------------------------------------------------------

    std::size_t begin = 0;

    while (begin < edges.size()) {
      std::size_t end = begin + 1;

      while (end < edges.size() && edges[end].key == edges[begin].key) {
        ++end;
      }

      const std::size_t incident_count = end - begin;

      if (incident_count == 2) {
        // Common manifold case.
        const int f0 = edges[begin].face;
        const int f1 = edges[begin + 1].face;

        dual_graph[f0].push_back(f1);
        dual_graph[f1].push_back(f0);

      } else if (incident_count > 2) {
        // Non-manifold edge: connect all incident faces.
        for (std::size_t i = begin; i < end; ++i) {
          for (std::size_t j = i + 1; j < end; ++j) {
            const int f0 = edges[i].face;
            const int f1 = edges[j].face;

            dual_graph[f0].push_back(f1);
            dual_graph[f1].push_back(f0);
          }
        }
      }

      begin = end;
    }

    // ----------------------------------------------------------
    // Remove duplicate graph edges.
    // ----------------------------------------------------------

    for (auto& neighbors : dual_graph) {
      std::sort(neighbors.begin(), neighbors.end());

      neighbors.erase(std::unique(neighbors.begin(), neighbors.end()),
                      neighbors.end());
    }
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
