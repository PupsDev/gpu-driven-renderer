#ifndef RENDERER_CAMERA_CAMERA_CONTROLLER_H_
#define RENDERER_CAMERA_CAMERA_CONTROLLER_H_

namespace renderer {

class Camera;
class Window;

class CameraController {
public:
  CameraController() = default;

  void Update(Camera& camera, const Window& window,
              bool capture_mouse);

  void OnScroll(Camera& camera, float offset);

private:
  double previous_x_ = 0.0;
  double previous_y_ = 0.0;

  bool initialized_ = false;

  float orbit_speed_ = 0.25f;
  float pan_speed_ = 0.002f;
  float zoom_speed_ = 0.1f;
};

}  // namespace renderer

#endif  // RENDERER_CAMERA_CAMERA_CONTROLLER_H_