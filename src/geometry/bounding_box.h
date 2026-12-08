#ifndef RENDERER_GEOMETRY_BOUNDING_BOX_H_
#define RENDERER_GEOMETRY_BOUNDING_BOX_H_

#include <glm/glm.hpp>

#include <array>
#include <limits>
#include <span>

namespace renderer {

class BoundingBox {
public:
  BoundingBox() = default;

  BoundingBox(const glm::vec3& min,
              const glm::vec3& max);

  static BoundingBox FromPoints(
      std::span<const glm::vec3> points);

  void Expand(const glm::vec3& point);
  void Expand(const BoundingBox& box);

  void Reset();

  bool IsValid() const;
  bool Contains(const glm::vec3& point) const;
  bool Intersects(const BoundingBox& box) const;

  glm::vec3 GetCenter() const;
  glm::vec3 GetSize() const;
  glm::vec3 GetExtents() const;

  float GetDiagonal() const;
  float GetVolume() const;
  float GetSurfaceArea() const;

  std::array<glm::vec3, 8> GetCorners() const;

  BoundingBox Transformed(const glm::mat4& matrix) const;

  const glm::vec3& min() const { return min_; }
  const glm::vec3& max() const { return max_; }

private:
  glm::vec3 min_{std::numeric_limits<float>::infinity()};
  glm::vec3 max_{-std::numeric_limits<float>::infinity()};
};

}  // namespace renderer

#endif  // RENDERER_GEOMETRY_BOUNDING_BOX_H_