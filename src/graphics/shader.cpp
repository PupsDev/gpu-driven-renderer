#include "graphics/shader.h"

#include <filesystem>
#include <fstream>
#include <glm/gtc/type_ptr.hpp>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace renderer {

std::string ReadFile(const std::string& path) {
  const auto absolute_path = std::filesystem::absolute(path);

  std::ifstream file(absolute_path);

  if (!file.is_open()) {
    throw std::runtime_error("Failed to open shader file: " +
                             absolute_path.string());
  }

  std::stringstream stream;
  stream << file.rdbuf();

  if (file.bad() || stream.bad()) {
    throw std::runtime_error("Failed to read shader file: " +
                             absolute_path.string());
  }

  return stream.str();
}

GLuint CompileShader(GLenum type, const std::string& path) {
  const std::string source = ReadFile(path);
  const char* source_ptr = source.c_str();

  const GLuint shader = glCreateShader(type);

  if (shader == 0) {
    throw std::runtime_error("Failed to create shader: " + path);
  }

  glShaderSource(shader, 1, &source_ptr, nullptr);
  glCompileShader(shader);

  GLint success = GL_FALSE;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

  if (success == GL_FALSE) {
    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);

    std::string log(length, '\0');
    glGetShaderInfoLog(shader, length, nullptr, log.data());

    glDeleteShader(shader);

    throw std::runtime_error("Shader compilation failed: " + path + "\n" + log);
  }

  return shader;
}

GLuint LinkProgram(const std::vector<GLuint>& shaders) {
  const GLuint program = glCreateProgram();

  if (program == 0) {
    throw std::runtime_error("Failed to create shader program");
  }
  for (const GLuint shader : shaders) {
    glAttachShader(program, shader);
  }

  glLinkProgram(program);

  GLint success = GL_FALSE;
  glGetProgramiv(program, GL_LINK_STATUS, &success);

  if (success == GL_FALSE) {
    GLint length = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);

    std::string log(length, '\0');
    glGetProgramInfoLog(program, length, nullptr, log.data());

    glDeleteProgram(program);

    throw std::runtime_error("Shader program linking failed:\n" + log);
  }

  for (const GLuint shader : shaders) {
    glDetachShader(program, shader);
  }

  return program;
}

Shader::Shader(const std::string& vertex_path,
               const std::string& fragment_path) {
  GLuint vertex_shader = 0;
  GLuint fragment_shader = 0;

  try {
    vertex_shader = CompileShader(GL_VERTEX_SHADER, vertex_path);

    fragment_shader = CompileShader(GL_FRAGMENT_SHADER, fragment_path);

    id_ = LinkProgram({vertex_shader, fragment_shader});

  } catch (...) {
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    throw;
  }

  glDeleteShader(vertex_shader);
  glDeleteShader(fragment_shader);
}

Shader::Shader(const std::string& compute_path) {
  GLuint compute_shader = 0;

  try {
    compute_shader = CompileShader(GL_COMPUTE_SHADER, compute_path);

    id_ = LinkProgram({compute_shader});

  } catch (...) {
    glDeleteShader(compute_shader);
    throw;
  }

  glDeleteShader(compute_shader);
}

Shader::~Shader() {
  if (id_ != 0) {
    glDeleteProgram(id_);
  }
}

void Shader::Bind() const { glUseProgram(id_); }

void Shader::Unbind() const { glUseProgram(0); }

void Shader::SetInt(const std::string& name, int value) {
  glProgramUniform1i(id_, GetUniformLocation(name), value);
}
void Shader::SetUInt(const std::string& name, std::uint32_t value) {
  glProgramUniform1ui(id_, GetUniformLocation(name), value);
}

void Shader::SetFloat(const std::string& name, float value) {
  glProgramUniform1f(id_, GetUniformLocation(name), value);
}

void Shader::SetVec3(const std::string& name, const glm::vec3& value) {
  glProgramUniform3fv(id_, GetUniformLocation(name), 1, glm::value_ptr(value));
}
void Shader::SetVec4(const std::string& name, const glm::vec4& value) {
  glProgramUniform4fv(id_, GetUniformLocation(name), 1, glm::value_ptr(value));
}
void Shader::SetMat4(const std::string& name, const glm::mat4& value) {
  glProgramUniformMatrix4fv(id_, GetUniformLocation(name), 1, GL_FALSE,
                            glm::value_ptr(value));
}

GLint Shader::GetUniformLocation(const std::string& name) {
  const auto it = uniform_locations_.find(name);

  if (it != uniform_locations_.end()) {
    return it->second;
  }

  const GLint location = glGetUniformLocation(id_, name.c_str());

  uniform_locations_.emplace(name, location);

  return location;
}

}  // namespace renderer