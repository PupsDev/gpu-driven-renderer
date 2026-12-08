#include "camera/camera_controller.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <cmath>

#include "camera/camera.h"
#include "platform/window.h"

namespace renderer {

void CameraController::Update(Camera& camera,
                              const Window& window,
                              bool capture_mouse) {
  GLFWwindow* handle = window.native_handle();

  double x, y;
  glfwGetCursorPos(handle, &x, &y);

  if (!initialized_) {
    previous_x_ = x;
    previous_y_ = y;
    initialized_ = true;
  }

  const float delta_x = static_cast<float>(x - previous_x_);
  const float delta_y = static_cast<float>(y - previous_y_);

  previous_x_ = x;
  previous_y_ = y;

  if (capture_mouse) {
    return;
  }

  // Orbit.
  if (glfwGetMouseButton(handle, GLFW_MOUSE_BUTTON_LEFT) ==
      GLFW_PRESS) {
    camera.Orbit(-delta_x * orbit_speed_,
                 delta_y * orbit_speed_);
      }

  // Pan.
  if (glfwGetMouseButton(handle, GLFW_MOUSE_BUTTON_MIDDLE) ==
      GLFW_PRESS) {
    const float scale = pan_speed_ * camera.distance();

    camera.Pan(-delta_x * scale, delta_y * scale);
      }
}

void CameraController::OnScroll(Camera& camera, float offset) {
  const float distance =
      camera.distance() * std::exp(-offset * zoom_speed_);

  camera.set_distance(distance);
}

}  // namespace renderer