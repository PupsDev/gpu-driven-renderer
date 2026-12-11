#include "camera/camera.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

#include "geometry/bounding_box.h"

namespace renderer {

void Camera::Fit(const BoundingBox& bounds, float aspect_ratio, float padding) {
  if (!bounds.IsValid() || aspect_ratio <= 0.0f) {
    return;
  }

  target_ = bounds.GetCenter();

  const float radius = std::max(bounds.GetDiagonal() * 0.5f, 0.001f);

  const float half_fov_y = glm::radians(fov_) * 0.5f;

  const float half_fov_x = std::atan(std::tan(half_fov_y) * aspect_ratio);

  const float half_fov = std::min(half_fov_x, half_fov_y);

  const float fit_radius = radius * std::max(padding, 1.0f);

  const float distance = fit_radius / std::sin(half_fov);

  set_distance(distance);

  near_plane_ = std::max(0.0001f, (distance_ - radius) * 0.5f);

  far_plane_ = std::max(near_plane_ * 2.0f, (distance_ + radius) * 2.0f);
}
CameraPose Camera::GetPose() const {
    if (pose_override_) {
        return *pose_override_;
    }

    const glm::mat4 inverse_view =
            glm::inverse(GetViewMatrix());

    CameraPose pose;

    pose.position = glm::vec3(inverse_view[3]);

    pose.orientation = glm::normalize(
            glm::quat_cast(glm::mat3(inverse_view)));

    pose.fov = fov_;

    return pose;
}
void Camera::SetPose(const CameraPose& pose) {
    pose_override_ = pose;

    pose_override_->orientation =
            glm::normalize(pose.orientation);

    fov_ = pose.fov;
}
void Camera::ClearPoseOverride() {
    pose_override_.reset();
}
void Camera::Orbit(float delta_x, float delta_y) {
  yaw_ += delta_x;
  pitch_ += delta_y;

  pitch_ = glm::clamp(pitch_, -89.0f, 89.0f);
}

void Camera::Pan(float delta_x, float delta_y) {
  target_ += GetRight() * delta_x;
  target_ += GetUp() * delta_y;
}

void Camera::Zoom(float delta) {
  constexpr float kZoomSpeed = 0.1f;

  set_distance(distance_ * std::exp(-delta * kZoomSpeed));
}

glm::vec3 Camera::GetPosition() const {
    if (pose_override_) {
        return pose_override_->position;
    }
    else
    {
        const float yaw = glm::radians(yaw_);
        const float pitch = glm::radians(pitch_);

        return target_ + glm::vec3(distance_ * std::cos(pitch) * std::sin(yaw),
                                   distance_ * std::sin(pitch),
                                   distance_ * std::cos(pitch) * std::cos(yaw));
    }

}

glm::vec3 Camera::GetForward() const {
    if (pose_override_) {
        return pose_override_->orientation *
               glm::vec3(0.0f, 0.0f, -1.0f);
    }

    return glm::normalize(target_ - GetPosition());
}

glm::vec3 Camera::GetRight() const {
  return glm::normalize(glm::cross(GetForward(), glm::vec3(0.0f, 1.0f, 0.0f)));
}

glm::vec3 Camera::GetUp() const {
  return glm::normalize(glm::cross(GetRight(), GetForward()));
}

glm::mat4 Camera::GetViewMatrix() const {
    if (pose_override_) {
        const auto& pose = *pose_override_;

        return glm::mat4_cast(
                glm::conjugate(pose.orientation))
               * glm::translate(
                glm::mat4(1.0f),
                -pose.position);
    }

    // Existing orbit camera implementation.

    return glm::lookAt(
            GetPosition(),
            target_,
            glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 Camera::GetProjectionMatrix(float aspect_ratio) const {
  const float near_plane = std::clamp(distance_ * 0.001f, 0.0001f, 0.1f);

  return glm::perspective(glm::radians(fov_), aspect_ratio, near_plane,
                          far_plane_);
}

void Camera::set_target(const glm::vec3& target) { target_ = target; }

void Camera::set_distance(float distance) {
  distance_ = glm::clamp(distance, 0.001f, 100000.0f);
}

}  // namespace renderer