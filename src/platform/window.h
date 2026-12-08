#ifndef RENDERER_PLATFORM_WINDOW_H_
#define RENDERER_PLATFORM_WINDOW_H_

#include <string>

struct GLFWwindow;

namespace renderer {

struct WindowConfig {
  int width = 1280;
  int height = 720;
  std::string title = "Renderer";
  bool vsync = false;
};

class Window {
public:
  explicit Window(const WindowConfig& config);
  ~Window();

  Window(const Window&) = delete;
  Window& operator=(const Window&) = delete;

  Window(Window&&) = delete;
  Window& operator=(Window&&) = delete;

  void MakeContextCurrent();
  void SwapBuffers();

  bool ShouldClose() const;
  void RequestClose();

  void set_vsync(bool enabled);
  void set_title(const std::string& title);

  int width() const;
  int height() const;

  int framebuffer_width() const;
  int framebuffer_height() const;

  GLFWwindow* native_handle() const;

private:
  GLFWwindow* window_ = nullptr;
};

}  // namespace renderer

#endif  // RENDERER_PLATFORM_WINDOW_H_