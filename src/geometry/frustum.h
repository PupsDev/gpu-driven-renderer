#ifndef RENDERER_GEOMETRY_FRUSTUM_H_
#define RENDERER_GEOMETRY_FRUSTUM_H_

#include <glm/glm.hpp>

#include <array>

namespace renderer {

struct BoundingSphere;

enum class FrustumPlane {
  kLeft = 0,
  kRight,
  kBottom,
  kTop,
  kNear,
  kFar
};

struct Frustum {
  std::array<glm::vec4, 6> planes{};

  static Frustum FromMatrix(
      const glm::mat4& view_projection);

  bool Intersects(
      const BoundingSphere& sphere) const;
};

}  // namespace renderer

#endif  // RENDERER_GEOMETRY_FRUSTUM_H_