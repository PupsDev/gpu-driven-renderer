#include <exception>
#include <stdexcept>
#include <iostream>

#include "application/application.h"
int main() {
  try {
    renderer::WindowConfig config;

    renderer::Application application(config);

    application.Run();

    return EXIT_SUCCESS;

  } catch (const std::exception& e) {
    std::cerr << "[Fatal error]\n" << e.what() << std::endl;

    return EXIT_FAILURE;
  }
}