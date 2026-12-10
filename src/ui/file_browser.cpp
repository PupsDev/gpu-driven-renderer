#include "ui/file_browser.h"

namespace renderer {

FileBrowser::FileBrowser(FileBrowserMode mode)
    : mode_(mode),
      browser_(ImGuiFileBrowserFlags_CloseOnEsc |
               (mode == FileBrowserMode::kSave
                    ? ImGuiFileBrowserFlags_EnterNewFilename |
                          ImGuiFileBrowserFlags_CreateNewDir
                    : 0)) {
  switch (mode_) {
    case FileBrowserMode::kOpen:
      browser_.SetTitle("Open mesh");
    browser_.SetTypeFilters({".obj", ".clusters"});
    break;

    case FileBrowserMode::kSave:
      browser_.SetTitle("Export clusters");
    browser_.SetTypeFilters({".clusters"});
    break;
  }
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

  if (mode_ == FileBrowserMode::kSave) {
    path.replace_extension(".clusters");
  }

  return path;
}

}  // namespace renderer