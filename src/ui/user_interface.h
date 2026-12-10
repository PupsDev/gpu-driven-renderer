#ifndef RENDERER_UI_USER_INTERFACE_H_
#define RENDERER_UI_USER_INTERFACE_H_
#include <cfloat>

#include "ui/file_browser.h"
#include "ui/panels/application_panel.h"
#include "ui/panels/scene_panel.h"
#include "ui/panels/statistics_panel.h"
#include <functional>
#include <filesystem>
namespace renderer {

class Window;
struct ApplicationSettings;
class Scene;
class AssetManager;

class UserInterface {
 public:
  explicit UserInterface(const Window& window);
  ~UserInterface();

  UserInterface(const UserInterface&) = delete;
  UserInterface& operator=(const UserInterface&) = delete;

  void BeginFrame();
  void EndFrame();
  void DrawMainMenu();
  bool WantsMouseCapture() const;
  float scroll_offset() const;
  void Draw(ApplicationSettings& settings, Scene& scene,
            const AssetManager& assets, const RenderStatistics& statistics);


 void SetExportCallback(
    std::function<void(const std::filesystem::path&)> callback);
 public:
  std::optional<std::filesystem::path> GetSelectedMeshPath();

 private:
 std::function<void(const std::filesystem::path&)>
      on_export_clusters_;
 FileBrowser open_browser_;
 FileBrowser save_browser_{FileBrowserMode::kSave};
  ScenePanel scene_panel_;
  StatisticsPanel statistics_panel_;

  bool show_demo_window_ = true;
};

}  // namespace renderer

#endif  // RENDERER_UI_USER_INTERFACE_H_