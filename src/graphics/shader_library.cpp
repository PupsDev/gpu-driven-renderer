#include "shader_library.h"

#include <stdexcept>
#include <utility>

namespace renderer {

Shader& ShaderLibrary::Load(const std::string& name,
                            const std::string& vertex_path,
                            const std::string& fragment_path) {
  if (Contains(name)) {
    return Get(name);
  }

  try {
    auto shader = std::make_unique<Shader>(vertex_path, fragment_path);

    Shader& result = *shader;

    shaders_.emplace(name, std::move(shader));

    return result;

  } catch (const std::exception& e) {
    throw std::runtime_error("Failed to load shader '" + name +
                             "'\n"
                             "  Vertex:   " +
                             vertex_path +
                             "\n"
                             "  Fragment: " +
                             fragment_path +
                             "\n"
                             "  Reason:   " +
                             e.what());
  }
}

Shader& ShaderLibrary::LoadCompute(const std::string& name,
                                   const std::string& compute_path) {
  if (Contains(name)) {
    return Get(name);
  }

  auto shader = std::make_unique<Shader>(compute_path);

  Shader& result = *shader;

  shaders_.emplace(name, std::move(shader));

  return result;
}

Shader& ShaderLibrary::Get(const std::string& name) const {
  const auto it = shaders_.find(name);

  if (it == shaders_.end()) {
    throw std::runtime_error("Shader not found: " + name);
  }

  return *it->second;
}

bool ShaderLibrary::Contains(const std::string& name) const {
  return shaders_.find(name) != shaders_.end();
}

}  // namespace renderer