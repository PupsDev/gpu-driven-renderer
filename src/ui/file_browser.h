#ifndef RENDERER_UI_FILE_BROWSER_H_
#define RENDERER_UI_FILE_BROWSER_H_

#include <imgui.h>
#include <imfilebrowser.h>

#include <filesystem>
#include <optional>

namespace renderer {

class FileBrowser {
public:
  FileBrowser();

  void Open();
  void Draw();

  std::optional<std::filesystem::path> GetSelectedPath();

private:
  ImGui::FileBrowser browser_;
};

}  // namespace renderer

#endif  // RENDERER_UI_FILE_BROWSER_H_