#ifndef RENDERER_GEOMETRY_BOUNDING_SPHERE_H_
#define RENDERER_GEOMETRY_BOUNDING_SPHERE_H_

#include <glm/glm.hpp>

#include <span>

namespace renderer {

class BoundingBox;

struct BoundingSphere {
  glm::vec3 center{0.0f};
  float radius = -1.0f;

  static BoundingSphere FromPoints(
      std::span<const glm::vec3> points);

  static BoundingSphere FromBoundingBox(
      const BoundingBox& bounds);

  bool IsValid() const;

  bool Contains(const glm::vec3& point) const;

  BoundingSphere Transformed(
      const glm::mat4& matrix,
      const glm::vec3& scale) const;
};

}  // namespace renderer

#endif  // RENDERER_GEOMETRY_BOUNDING_SPHERE_H_