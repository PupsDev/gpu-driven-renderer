#include "application.h"

#include <glad/glad.h>

#include "assets/mesh_loader.h"
#include "rendering/conventional/gpu_mesh.h"
#include "rendering/render_context.h"
#include "rendering/render_engine.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <unordered_set>
#include <functional>
#include <filesystem>
#include <utility>
#include <iostream>
#include <stdexcept>

#include "ui/user_interface.h"

namespace renderer {


void Application::ExportClusters(
    const std::filesystem::path& path) {
  std::vector<AssetId> ids;
  std::unordered_set<AssetId> visited;

  for (const auto& instance : scene_.instances()) {
    const AssetId id = instance.asset_id;

    if (!visited.insert(id).second) {
      continue;
    }

    if (!asset_manager_.HasClusters(id)) {
      std::cerr << "Asset has no clustered representation\n";
      return;
    }

    ids.push_back(id);
  }

  if (ids.empty()) {
    std::cerr << "No assets to export\n";
    return;
  }

  if (!asset_manager_.ExportClusters(path, ids)) {
    std::cerr << "Failed to export: " << path << '\n';
    return;
  }

  std::cout << "Successfully exported: " << path << '\n';
}
Application::Application(const WindowConfig& config) : window_config_(config) {
  Initialize();
}

Application::~Application() { Shutdown(); }

void Application::Initialize() {
  if (!glfwInit()) {
    throw std::runtime_error("Failed to initialize GLFW");
  }

  try {
    window_ = std::make_unique<Window>(window_config_);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
      throw std::runtime_error("Failed to initialize GLAD");
    }
    window_->set_vsync(settings_.vsync);
    applied_vsync_ = settings_.vsync;

    LoadMesh("resources/models/hermanlow.obj");
    /*const AssetId a = asset_manager_.LoadMesh("resources/models/bunny.obj");
    scene_.AddMesh(a);
    */
    auto& lighting = scene_.lighting();

    Light key;
    key.direction = {-1.0f, -1.0f, -2.0f};
    key.intensity = 1.0f;

    Light fill;
    fill.direction = {1.0f, -0.5f, -1.0f};
    fill.intensity = 0.35f;

    Light rim;
    rim.direction = {0.0f, -1.0f, 1.0f};
    rim.intensity = 0.5f;

    lighting.lights = {key, fill, rim};

    user_interface_ = std::make_unique<UserInterface>(*window_);
    user_interface_->SetExportCallback(
    [this](const std::filesystem::path& path) {
      ExportClusters(path);
    });
    render_engine_ = std::make_unique<RenderEngine>();

  } catch (...) {
    Shutdown();
    throw;
  }
}
void Application::LoadMesh(const std::filesystem::path& path) {
  ObjReaderSettings import_settings;

  import_settings.mode = ObjImportMode::kSeparateObjects;
  import_settings.preallocate = true;
  import_settings.triangulate = false;

  const auto ids = asset_manager_.Import(path, import_settings);

  if (ids.empty()) {
    std::cerr << "Failed to import: " << path << '\n';
    return;
  }

  // Identify assets requiring preprocessing.
  std::vector<AssetId> pending_ids;
  pending_ids.reserve(ids.size());

  for (AssetId id : ids) {
    if (!asset_manager_.HasClusters(id)) {
      pending_ids.push_back(id);
    }
  }

  // Preprocess only when necessary.
  if (!pending_ids.empty()) {
    asset_manager_.BuildClustersParallel(
        pending_ids, settings_.partitioning);
  }

  // Add instances to the scene.
  for (AssetId id : ids) {
    const MeshAsset& asset = asset_manager_.GetMesh(id);

    scene_.AddMesh(id, asset.name);
  }

  // Fit camera to scene.
  const int width = window_->framebuffer_width();
  const int height = window_->framebuffer_height();

  if (width > 0 && height > 0) {
    camera_.Fit(scene_.GetBounds(asset_manager_),
                static_cast<float>(width) / height);
  }
}
void Application::Shutdown() {
  user_interface_.reset();
  window_.reset();
  glfwTerminate();
}

void Application::Run() {
  double previous_time = glfwGetTime();

  while (!window_->ShouldClose()) {
    const double current_time = glfwGetTime();
    const float delta_time = static_cast<float>(current_time - previous_time);

    previous_time = current_time;

    glfwPollEvents();
    user_interface_->BeginFrame();
    user_interface_->Draw(settings_, scene_, asset_manager_,
                          render_engine_->statistics());

    Update(delta_time);
    Render(delta_time);

    user_interface_->EndFrame();

    window_->SwapBuffers();
  }
}
void Application::PrepareRenderingResources() {
  // Reclaim GPU memory from completed releases.
  asset_manager_.CollectGarbage();

  const auto& rendering = settings_.rendering;
  const auto mode = rendering.clustered.submission_mode;
  const bool requires_pool =
      mode == ClusterSubmissionMode::kIndirectGpuPooled ||
      mode == ClusterSubmissionMode::kIndirectGpuScene;

  if (!requires_pool) {
    return;
  }

  for (const MeshInstance& instance : scene_.instances()) {
    if (!instance.visible) {
      continue;
    }

    if (!asset_manager_.HasMesh(instance.asset_id)) {
      continue;
    }

    if (!asset_manager_.HasClusters(instance.asset_id)) {
      continue;
    }

    asset_manager_.BuildPooledGeometry(instance.asset_id);
  }
}
void Application::Update(float delta_time) {
  if (settings_.vsync != applied_vsync_) {
    window_->set_vsync(settings_.vsync);
    applied_vsync_ = settings_.vsync;
  }
  // Update input, camera and scene.
  const bool capture_mouse = user_interface_->WantsMouseCapture();

  camera_controller_.Update(camera_, *window_, capture_mouse);

  if (!capture_mouse) {
    const float scroll = user_interface_->scroll_offset();

    if (scroll != 0.0f) {
      camera_controller_.OnScroll(camera_, scroll);
    }
  }

  if (auto path = user_interface_->GetSelectedMeshPath()) {
    try {
      LoadMesh(*path);
    } catch (const std::exception& e) {
      std::cerr << "Failed to load mesh: " << e.what() << '\n';
    }
  }
  PrepareRenderingResources();
}

void Application::Render(float delta_time) {
  const int width = window_->framebuffer_width();
  const int height = window_->framebuffer_height();

  if (width == 0 || height == 0) {
    return;
  }

  glViewport(0, 0, width, height);

  glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  render_engine_->Render({scene_, camera_, settings_.rendering, asset_manager_,
                          window_->framebuffer_width(),
                          window_->framebuffer_height(), delta_time});
}

}  // namespace renderer