#ifndef RENDERER_UI_FILE_BROWSER_H_
#define RENDERER_UI_FILE_BROWSER_H_

#include <imgui.h>
#include <imfilebrowser.h>

#include <filesystem>
#include <optional>

namespace renderer {

enum class FileBrowserMode {
  kOpen,
  kSave
};

class FileBrowser {
public:
  explicit FileBrowser(
      FileBrowserMode mode = FileBrowserMode::kOpen);

  void Open();
  void Draw();

  std::optional<std::filesystem::path> GetSelectedPath();

private:
  FileBrowserMode mode_;
  ImGui::FileBrowser browser_;
};

}  // namespace renderer

#endif  // RENDERER_UI_FILE_BROWSER_H_