#include "geometry/bounding_sphere.h"

#include <algorithm>
#include <cmath>

#include "geometry/bounding_box.h"

namespace renderer {

BoundingSphere BoundingSphere::FromPoints(
    std::span<const glm::vec3> points) {
  if (points.empty()) {
    return {};
  }

  const BoundingBox bounds =
      BoundingBox::FromPoints(points);

  if (!bounds.IsValid()) {
    return {};
  }

  BoundingSphere sphere;
  sphere.center = bounds.GetCenter();

  float radius_squared = 0.0f;

  for (const glm::vec3& point : points) {
    const glm::vec3 offset = point - sphere.center;

    radius_squared = std::max(
        radius_squared,
        glm::dot(offset, offset));
  }

  sphere.radius = std::sqrt(radius_squared);

  return sphere;
}

BoundingSphere BoundingSphere::FromBoundingBox(
    const BoundingBox& bounds) {
  if (!bounds.IsValid()) {
    return {};
  }

  return {
    bounds.GetCenter(),
    bounds.GetDiagonal() * 0.5f
};
}

bool BoundingSphere::IsValid() const {
  return radius >= 0.0f &&
         std::isfinite(radius) &&
         std::isfinite(center.x) &&
         std::isfinite(center.y) &&
         std::isfinite(center.z);
}

bool BoundingSphere::Contains(
    const glm::vec3& point) const {
  if (!IsValid()) {
    return false;
  }

  const glm::vec3 offset = point - center;

  return glm::dot(offset, offset) <= radius * radius;
}

BoundingSphere BoundingSphere::Transformed(
    const glm::mat4& matrix,
    const glm::vec3& scale) const {
  if (!IsValid()) {
    return {};
  }

  const glm::vec3 abs_scale = glm::abs(scale);

  const float max_scale = std::max({
      abs_scale.x,
      abs_scale.y,
      abs_scale.z
  });

  return {
    glm::vec3(matrix * glm::vec4(center, 1.0f)),
    radius * max_scale
};
}

}  // namespace renderer