#ifndef RENDERER_GEOMETRY_PAYLOAD_GEOMETRY_PAYLOAD_H_
#define RENDERER_GEOMETRY_PAYLOAD_GEOMETRY_PAYLOAD_H_

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include <glm/glm.hpp>

#include "geometry/payload/geometry_id.h"

namespace renderer {
struct GeometryPayloadView {
  std::span<const glm::vec3> positions;
  std::span<const std::uint32_t> indices;

  [[nodiscard]] std::size_t vertex_bytes() const {
    return positions.size_bytes();
  }

  [[nodiscard]] std::size_t index_bytes() const {
    return indices.size_bytes();
  }

  [[nodiscard]] std::size_t size_bytes() const {
    return vertex_bytes() + index_bytes();
  }

  [[nodiscard]] bool empty() const {
    return positions.empty() || indices.empty();
  }
};
struct GeometryPayload {
  GeometryId id = kInvalidGeometryId;

  std::vector<glm::vec3> positions;
  std::vector<std::uint32_t> indices;

  [[nodiscard]] std::size_t vertex_count() const {
    return positions.size();
  }

  [[nodiscard]] std::size_t index_count() const {
    return indices.size();
  }

  [[nodiscard]] std::size_t triangle_count() const {
    return indices.size() / 3;
  }

  [[nodiscard]] std::size_t vertex_bytes() const {
    return positions.size() * sizeof(glm::vec3);
  }

  [[nodiscard]] std::size_t index_bytes() const {
    return indices.size() * sizeof(std::uint32_t);
  }

  [[nodiscard]] std::size_t size_bytes() const {
    return vertex_bytes() + index_bytes();
  }

  [[nodiscard]] bool empty() const {
    return positions.empty() || indices.empty();
  }

  [[nodiscard]] bool IsValid() const {
    if (empty() || indices.size() % 3 != 0) {
      return false;
    }

    for (std::uint32_t index : indices) {
      if (index >= positions.size()) {
        return false;
      }
    }

    return true;
  }
  [[nodiscard]] GeometryPayloadView View() const {
    return {
      positions,
      indices
  };
  }
};



}  // namespace renderer

#endif