#ifndef RENDERER_APPLICATION_APPLICATION_H_
#define RENDERER_APPLICATION_APPLICATION_H_

#include <core/mesh_copy_settings.h>

#include <filesystem>
#include <memory>

#include "application_settings.h"
#include "assets/asset_manager.h"
#include "camera/camera.h"
#include "camera/camera_controller.h"
#include "platform/window.h"
#include "scene/scene.h"
#include "animation/animation_player.h"
#include "camera/camera_animation.h"
#include "camera/camera_animation_controller.h"

namespace renderer {
class UserInterface;
class RenderEngine;
class Scene;
class Camera;

class Application {
 public:
  explicit Application(const WindowConfig& config = WindowConfig{});
  ~Application();

  Application(const Application&) = delete;
  Application& operator=(const Application&) = delete;

  Application(Application&&) = delete;
  Application& operator=(Application&&) = delete;

  void Run();

 private:
 void LoadMesh(const std::filesystem::path& path);
 void ExportClusters(const std::filesystem::path& path);
  void Initialize();
  void Shutdown();
  void PrepareRenderingResources();
  void Update(float delta_time);
  void Render(float delta_time);
void GenerateMeshCopies(
 const MeshCopySettings& settings);

void UpdateCamera(float delta_time);
void CaptureCameraKeyframe(float time);
void UpdateCameraAnimation(float dt);
void PlayCameraAnimation();

private:
 void TestGeometryResidency(AssetId id);
 void TestResidencyManager(AssetId id);

  WindowConfig window_config_;

  std::unique_ptr<Window> window_;
  std::unique_ptr<UserInterface> user_interface_;
  std::unique_ptr<RenderEngine> render_engine_;
  ApplicationSettings settings_;

  AssetManager asset_manager_;
  Scene scene_;
  Camera camera_;
  CameraController camera_controller_;
  CameraAnimationController camera_animation_controller_;
  bool applied_vsync_ = true;


};

}  // namespace renderer

#endif  // RENDERER_APPLICATION_APPLICATION_H_