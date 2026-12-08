#include "geometry/bounding_box.h"

#include <cmath>

namespace renderer {

BoundingBox::BoundingBox(const glm::vec3& min,
                         const glm::vec3& max)
    : min_(min), max_(max) {}

BoundingBox BoundingBox::FromPoints(
    std::span<const glm::vec3> points) {
  BoundingBox box;

  for (const glm::vec3& point : points) {
    box.Expand(point);
  }

  return box;
}

void BoundingBox::Expand(const glm::vec3& point) {
  min_ = glm::min(min_, point);
  max_ = glm::max(max_, point);
}

void BoundingBox::Expand(const BoundingBox& box) {
  if (!box.IsValid()) {
    return;
  }

  Expand(box.min());
  Expand(box.max());
}

void BoundingBox::Reset() {
  *this = BoundingBox{};
}

bool BoundingBox::IsValid() const {
  for (int i = 0; i < 3; ++i) {
    if (!std::isfinite(min_[i]) ||
        !std::isfinite(max_[i]) ||
        min_[i] > max_[i]) {
      return false;
    }
  }

  return true;
}

bool BoundingBox::Contains(const glm::vec3& point) const {
  return IsValid() &&
         glm::all(glm::greaterThanEqual(point, min_)) &&
         glm::all(glm::lessThanEqual(point, max_));
}

bool BoundingBox::Intersects(const BoundingBox& box) const {
  return IsValid() && box.IsValid() &&
         glm::all(glm::lessThanEqual(min_, box.max_)) &&
         glm::all(glm::greaterThanEqual(max_, box.min_));
}

glm::vec3 BoundingBox::GetCenter() const {
  return (min_ + max_) * 0.5f;
}

glm::vec3 BoundingBox::GetSize() const {
  return max_ - min_;
}

glm::vec3 BoundingBox::GetExtents() const {
  return GetSize() * 0.5f;
}

float BoundingBox::GetDiagonal() const {
  return glm::length(GetSize());
}

float BoundingBox::GetVolume() const {
  const glm::vec3 size = GetSize();

  return size.x * size.y * size.z;
}

float BoundingBox::GetSurfaceArea() const {
  const glm::vec3 size = GetSize();

  return 2.0f * (
      size.x * size.y +
      size.y * size.z +
      size.z * size.x);
}

std::array<glm::vec3, 8> BoundingBox::GetCorners() const {
  return {{
      {min_.x, min_.y, min_.z},
      {max_.x, min_.y, min_.z},
      {max_.x, max_.y, min_.z},
      {min_.x, max_.y, min_.z},

      {min_.x, min_.y, max_.z},
      {max_.x, min_.y, max_.z},
      {max_.x, max_.y, max_.z},
      {min_.x, max_.y, max_.z}
  }};
}

BoundingBox BoundingBox::Transformed(
    const glm::mat4& matrix) const {
  BoundingBox result;

  if (!IsValid()) {
    return result;
  }

  for (const glm::vec3& corner : GetCorners()) {
    result.Expand(
        glm::vec3(matrix * glm::vec4(corner, 1.0f)));
  }

  return result;
}

}  // namespace renderer