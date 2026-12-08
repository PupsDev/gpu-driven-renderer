#include "ui/file_browser.h"

namespace renderer {

FileBrowser::FileBrowser()
    : browser_(ImGuiFileBrowserFlags_CloseOnEsc) {
  browser_.SetTitle("Open mesh");
  browser_.SetTypeFilters({".obj"});
}

void FileBrowser::Open() {
  browser_.Open();
}

void FileBrowser::Draw() {
  browser_.Display();
}

std::optional<std::filesystem::path>
FileBrowser::GetSelectedPath() {
  if (!browser_.HasSelected()) {
    return std::nullopt;
  }

  auto path = browser_.GetSelected();

  browser_.ClearSelected();

  return path;
}

}  // namespace renderer