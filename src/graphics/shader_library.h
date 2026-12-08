#include <memory>

#include "shader.h"

namespace renderer {
class ShaderLibrary {
 public:
  Shader& Load(const std::string& name, const std::string& vertex_path,
               const std::string& fragment_path);

  Shader& LoadCompute(const std::string& name, const std::string& compute_path);

  Shader& Get(const std::string& name) const;

  bool Contains(const std::string& name) const;

 private:
  std::unordered_map<std::string, std::unique_ptr<Shader>> shaders_;
};
}  // namespace renderer