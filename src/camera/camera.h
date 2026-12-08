#ifndef RENDERER_CAMERA_CAMERA_H_
#define RENDERER_CAMERA_CAMERA_H_

#include <glm/glm.hpp>

namespace renderer {
class BoundingBox;
class Camera {
 public:
  Camera() = default;

  void Orbit(float delta_x, float delta_y);
  void Pan(float delta_x, float delta_y);
  void Zoom(float delta);

  glm::vec3 GetPosition() const;
  glm::vec3 GetForward() const;
  glm::vec3 GetRight() const;
  glm::vec3 GetUp() const;

  glm::mat4 GetViewMatrix() const;
  glm::mat4 GetProjectionMatrix(float aspect_ratio) const;

  void Fit(const BoundingBox& bounds, float aspect_ratio, float padding = 1.2f);

  const glm::vec3& target() const { return target_; }

  float distance() const { return distance_; }
  float fov() const { return fov_; }
  float near_plane() const { return near_plane_; }
  float far_plane() const { return far_plane_; }

  void set_target(const glm::vec3& target);
  void set_distance(float distance);

 private:
  glm::vec3 target_{0.0f};

  float distance_ = 5.0f;

  float yaw_ = 0.0f;
  float pitch_ = 0.0f;

  float fov_ = 45.0f;
  float near_plane_ = 0.001f;
  float far_plane_ = 100000.0f;
};

}  // namespace renderer

#endif  // RENDERER_CAMERA_CAMERA_H_