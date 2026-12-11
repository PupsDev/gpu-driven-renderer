#include "ui/user_interface.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <stdexcept>

#include "application/application_settings.h"
#include "platform/window.h"
#include "ui/panels/renderer_panel.h"
#include "ui/panel_layout.h"
namespace renderer {

UserInterface::UserInterface(const Window& window) {
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();

  ImGuiIO& io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

  ImGui::StyleColorsDark();

  if (!ImGui_ImplGlfw_InitForOpenGL(window.native_handle(), true)) {
    ImGui::DestroyContext();
    throw std::runtime_error("Failed to initialize ImGui GLFW backend");
  }

  if (!ImGui_ImplOpenGL3_Init("#version 460 core")) {
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    throw std::runtime_error("Failed to initialize ImGui OpenGL backend");
  }
}

UserInterface::~UserInterface() {
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
}

void UserInterface::BeginFrame() {
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();
}

void UserInterface::EndFrame() {
  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
bool UserInterface::WantsMouseCapture() const {
  return ImGui::GetIO().WantCaptureMouse;
}
void UserInterface::DrawMainMenu() {
  if (ImGui::BeginMainMenuBar()) {
    if (ImGui::BeginMenu("File")) {
      if (ImGui::MenuItem("Open...")) {
        open_browser_.Open();
      }

      if (ImGui::MenuItem("Export clusters...")) {
        save_browser_.Open();
      }

      ImGui::EndMenu();
    }

    ImGui::EndMainMenuBar();
  }
}
std::optional<std::filesystem::path> UserInterface::GetSelectedMeshPath() {
  return open_browser_.GetSelectedPath();
}
void UserInterface::SetExportCallback(
    std::function<void(const std::filesystem::path&)> callback) {
  on_export_clusters_ = std::move(callback);
}
float UserInterface::scroll_offset() const { return ImGui::GetIO().MouseWheel; }

    void UserInterface::Draw(
            ApplicationSettings& settings,
            Scene& scene,
            const AssetManager& assets,
            const RenderStatistics& statistics,
            Camera& camera,
            CameraAnimationController& animation){

        DrawMainMenu();

        const PanelLayout layout = PanelLayout::Compute();

        DrawApplicationPanel(
                settings,
                camera,
                animation,
                layout.application);

        scene_panel_.Draw(
                scene,
                assets,
                layout.scene);

        // Right sidebar.
        DrawRendererPanel(
                settings.rendering,
                layout.renderer);

        statistics_panel_.Draw(
                statistics,
                layout.statistics);

        // File dialogs.
        open_browser_.Draw();
        save_browser_.Draw();

        // Export requests.
        if (auto path = save_browser_.GetSelectedPath()) {
            if (on_export_clusters_) {
                on_export_clusters_(*path);
            }
        }
    }

}  // namespace renderer