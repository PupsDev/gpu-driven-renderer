#ifndef RENDERER_GRAPHICS_SHADER_H_
#define RENDERER_GRAPHICS_SHADER_H_

#include <glad/glad.h>

#include <glm/glm.hpp>
#include <string>
#include <unordered_map>

namespace renderer {

class Shader {
 public:
  // Graphics program.
  Shader(const std::string& vertex_path, const std::string& fragment_path);

  // Compute program.
  explicit Shader(const std::string& compute_path);

  ~Shader();

  Shader(const Shader&) = delete;
  Shader& operator=(const Shader&) = delete;

  void Bind() const;
  void Unbind() const;

  void SetInt(const std::string& name, int value);
  void SetUInt(const std::string& name, std::uint32_t value);

  void SetFloat(const std::string& name, float value);

  void SetVec3(const std::string& name, const glm::vec3& value);

  void SetVec4(const std::string& name, const glm::vec4& value);

  void SetMat4(const std::string& name, const glm::mat4& value);

  GLuint id() const { return id_; }

 private:
  GLint GetUniformLocation(const std::string& name);

  GLuint id_ = 0;

  std::unordered_map<std::string, GLint> uniform_locations_;
};

}  // namespace renderer

#endif  // RENDERER_GRAPHICS_SHADER_H_