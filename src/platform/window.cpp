#include "window.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <stdexcept>

namespace renderer {

Window::Window(const WindowConfig& config) {
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  window_ = glfwCreateWindow(config.width, config.height, config.title.c_str(),
                             nullptr, nullptr);

  if (window_ == nullptr) {
    throw std::runtime_error("Failed to create GLFW window");
  }

  MakeContextCurrent();
  set_vsync(config.vsync);
}

Window::~Window() {
  if (window_ != nullptr) {
    glfwDestroyWindow(window_);
  }
}

void Window::MakeContextCurrent() { glfwMakeContextCurrent(window_); }

void Window::SwapBuffers() { glfwSwapBuffers(window_); }

bool Window::ShouldClose() const {
  return glfwWindowShouldClose(window_) == GLFW_TRUE;
}

void Window::RequestClose() { glfwSetWindowShouldClose(window_, GLFW_TRUE); }

void Window::set_vsync(bool enabled) {
  MakeContextCurrent();
  glfwSwapInterval(enabled ? 1 : 0);
}

void Window::set_title(const std::string& title) {
  glfwSetWindowTitle(window_, title.c_str());
}

int Window::width() const {
  int width;
  glfwGetWindowSize(window_, &width, nullptr);
  return width;
}

int Window::height() const {
  int height;
  glfwGetWindowSize(window_, nullptr, &height);
  return height;
}

int Window::framebuffer_width() const {
  int width;
  glfwGetFramebufferSize(window_, &width, nullptr);
  return width;
}

int Window::framebuffer_height() const {
  int height;
  glfwGetFramebufferSize(window_, nullptr, &height);
  return height;
}

GLFWwindow* Window::native_handle() const { return window_; }

}  // namespace renderer