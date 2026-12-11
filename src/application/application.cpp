#include "application.h"

#include <glad/glad.h>

#include "assets/mesh_loader.h"
#include "rendering/conventional/gpu_mesh.h"
#include "rendering/render_context.h"
#include "rendering/render_engine.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <core/profilling/scoped_timer.h>

#include <filesystem>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <unordered_set>
#include <utility>

#include "geometry/payload/geometry_payload_builder.h"
#include "geometry/payload/geometry_store.h"
#include "rendering/geometry/geometry_allocation.h"
#include "rendering/geometry/geometry_pool.h"
#include "rendering/residency/residency_manager.h"
#include "ui/user_interface.h"
#include <random>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include "core/mesh_copy_settings.h"

namespace renderer {

void Application::TestGeometryResidency(AssetId id) {
  const MeshAsset& asset = asset_manager_.GetMesh(id);

  if (!asset.clustered ||
      asset.clustered->mesh.clusters.empty()) {
    return;
      }

  // Create a small, independent test pool.
  constexpr std::size_t kMiB = 1024 * 1024;

  GeometryPool pool(
      4 * kMiB,  // Vertex capacity.
      4 * kMiB,  // Index capacity.
      1 * kMiB   // Cluster metadata capacity.
  );

  // Extract a single self-contained cluster.
  const GeometryPayload payload =
      GeometryPayloadBuilder::FromCluster(
          asset.mesh,
          asset.clustered->mesh,
          0);

  const std::size_t initial_memory =
      pool.GetUsedMemory();

  // Upload the cluster independently.
  const GeometryHandle handle =
      pool.Upload(payload);

  const GeometryAllocation allocation =
      pool.GetAllocation(handle);

  std::cout
      << "\n--- Independent residency test ---\n"
      << "Handle: " << handle << '\n'
      << "Vertices: " << allocation.vertex_count << '\n'
      << "Indices: " << allocation.index_count << '\n'
      << "Vertex offset: "
      << allocation.vertices.offset << '\n'
      << "Index offset: "
      << allocation.indices.offset << '\n'
      << "Payload bytes: "
      << payload.size_bytes() << '\n'
      << "Allocated bytes: "
      << allocation.GetMemorySize() << '\n'
      << "Pool memory before upload: "
      << initial_memory << '\n'
      << "Pool memory after upload: "
      << pool.GetUsedMemory() << '\n';

  // Release the physical allocation.
  pool.Release(handle);

  std::cout
      << "Handle valid after release: "
      << pool.Contains(handle) << '\n';

  // Testing only: ensure deferred releases can complete.
  glFinish();

  pool.CollectGarbage();

  std::cout
      << "Pool memory after garbage collection: "
      << pool.GetUsedMemory() << '\n'
      << "Pending releases: "
      << pool.pending_release_count() << '\n'
      << "----------------------------------\n";
}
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

    user_interface_->getScenePanel().SetGenerateCopiesCallback(
    [this](const MeshCopySettings& settings) {
      GenerateMeshCopies(settings);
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
  // Build CPU geometry payloads.
  for (AssetId id : ids) {
    asset_manager_.BuildGeometryPayloads(id);
  }

  // Test residency on the first asset only.
  if (!ids.empty()) {
    TestResidencyManager(ids.front());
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
#include <random>
#include <iostream>

void Application::GenerateMeshCopies(
    const MeshCopySettings& settings) {
  if (scene_.instances().empty() || settings.count <= 0) {
    return;
  }

  const AssetId source_id =
      scene_.instances().front().asset_id;

  const MeshAsset& source =
      asset_manager_.GetMesh(source_id);

  const std::string source_name = source.name;

  std::mt19937 generator(settings.seed);

  std::uniform_real_distribution<float> position_dist(
      -settings.extent, settings.extent);

  std::uniform_real_distribution<float> rotation_dist(
      0.0f, 360.0f);

  for (int i = 0; i < settings.count; ++i) {
    const std::string name =
        source_name + "_copy_" + std::to_string(i);

    // Create an independent mesh asset.
    const AssetId id =
        asset_manager_.DuplicateMesh(source_id, name);

    // Generate random transformation.
    Transform transform;

    transform.position = glm::vec3(
        position_dist(generator),
        position_dist(generator),
        position_dist(generator));

    if (settings.random_rotation) {
      transform.rotation = glm::vec3(
          rotation_dist(generator),
          rotation_dist(generator),
          rotation_dist(generator));
    }

    // Add the independent asset to the scene.
    scene_.AddMesh(id, name, transform);
  }

  // Fit camera to the expanded scene.
  const int width = window_->framebuffer_width();
  const int height = window_->framebuffer_height();

  if (width > 0 && height > 0) {
    camera_.Fit(
        scene_.GetBounds(asset_manager_),
        static_cast<float>(width) / height);
  }

  std::cout << "Generated " << settings.count
            << " independent mesh copies\n";
}
void Application::TestResidencyManager(AssetId id) {
  const MeshAsset& asset =
      asset_manager_.GetMesh(id);

  const GeometryStore& store =
      asset_manager_.GetGeometryStore();

  if (asset.cluster_payload_ids.empty()) {
    return;
  }

  constexpr std::size_t kKiB = 1024;

  GeometryPool pool(
      128 * kKiB,  // Vertex capacity.
      256 * kKiB,  // Index capacity.
      64 * kKiB);  // Cluster metadata capacity.

  ResidencyManager residency(store, pool);

  residency.BeginFrame(1);

  std::size_t failed_uploads = 0;

  {
    ScopedTimer timer("Residency uploads");

    for (GeometryId geometry_id :
         asset.cluster_payload_ids) {
      if (!residency.EnsureResident(geometry_id)) {
        ++failed_uploads;
      }
         }
  }

  std::cout
      << "\n--- Residency manager test ---\n"
      << "Asset: " << asset.name << '\n'
      << "CPU payloads: "
      << asset.cluster_payload_ids.size() << '\n'
      << "Resident payloads: "
      << residency.resident_count() << '\n'
      << "Resident bytes: "
      << residency.resident_bytes() << '\n'
      << "Failed allocations: "
      << failed_uploads << '\n'
      << "Pool usage: "
      << pool.GetUsedMemory() << '\n'
      << "Pool capacity: "
      << pool.GetCapacity() << '\n';

  residency.Clear();

  // Diagnostic test only.
  glFinish();

  pool.CollectGarbage();

  std::cout
      << "Resident payloads after clear: "
      << residency.resident_count() << '\n'
      << "Pool usage after collection: "
      << pool.GetUsedMemory() << '\n'
      << "CPU payloads remaining: "
      << store.size() << '\n'
      << "------------------------------\n";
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

      user_interface_->Draw(
              settings_,
              scene_,
              asset_manager_,
              render_engine_->statistics(),
              camera_,
              camera_animation_controller_);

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
    void Application::UpdateCamera(float delta_time) {

        if (!camera_animation_controller_.enabled() ||
            camera_animation_controller_.recording()) {

            camera_.ClearPoseOverride();

            const bool capture_mouse =
                    user_interface_->WantsMouseCapture();

            camera_controller_.Update(
                    camera_, *window_, capture_mouse);

            if (!capture_mouse) {
                const float scroll =
                        user_interface_->scroll_offset();

                if (scroll != 0.0f) {
                    camera_controller_.OnScroll(
                            camera_, scroll);
                }
            }
        }

        camera_animation_controller_.Update(
                camera_, delta_time);
    }
    void Application::Update(float delta_time) {
        // Update application settings.
        if (settings_.vsync != applied_vsync_) {
            window_->set_vsync(settings_.vsync);
            applied_vsync_ = settings_.vsync;
        }

        // Update camera.
        UpdateCamera(delta_time);

        // Process mesh loading.
        if (auto path = user_interface_->GetSelectedMeshPath()) {
            try {
                LoadMesh(*path);
            } catch (const std::exception& e) {
                std::cerr << "Failed to load mesh: "
                          << e.what() << '\n';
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