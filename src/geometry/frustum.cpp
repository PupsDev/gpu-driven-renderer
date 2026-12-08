#include "geometry/frustum.h"

#include <cmath>

#include "geometry/bounding_sphere.h"

namespace renderer {

Frustum Frustum::FromMatrix(
    const glm::mat4& view_projection) {
  Frustum frustum;

  // GLM uses column-major matrix indexing.
  const glm::mat4 rows = glm::transpose(view_projection);

  const glm::vec4& row0 = rows[0];
  const glm::vec4& row1 = rows[1];
  const glm::vec4& row2 = rows[2];
  const glm::vec4& row3 = rows[3];

  frustum.planes[0] = row3 + row0;  // Left.
  frustum.planes[1] = row3 - row0;  // Right.
  frustum.planes[2] = row3 + row1;  // Bottom.
  frustum.planes[3] = row3 - row1;  // Top.
  frustum.planes[4] = row3 + row2;  // Near.
  frustum.planes[5] = row3 - row2;  // Far.

  for (glm::vec4& plane : frustum.planes) {
    const float length =
        glm::length(glm::vec3(plane));

    if (length > 0.0f && std::isfinite(length)) {
      plane /= length;
    } else {
      plane = glm::vec4(0.0f);
    }
  }

  return frustum;
}

bool Frustum::Intersects(
    const BoundingSphere& sphere) const {
  // Conservatively retain invalid bounds.
  if (!sphere.IsValid()) {
    return true;
  }

  for (const glm::vec4& plane : planes) {
    const float distance =
        glm::dot(glm::vec3(plane), sphere.center) +
        plane.w;

    if (distance < -sphere.radius) {
      return false;
    }
  }

  return true;
}

}  // namespace renderer