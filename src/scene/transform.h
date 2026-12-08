#ifndef RENDERER_SCENE_TRANSFORM_H_
#define RENDERER_SCENE_TRANSFORM_H_

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace renderer {

struct Transform {
  glm::vec3 position{0.0f};
  glm::vec3 rotation{0.0f};  // Euler angles in degrees.
  glm::vec3 scale{1.0f};

  glm::mat4 GetMatrix() const {
    const glm::mat4 translation_matrix =
        glm::translate(glm::mat4(1.0f), position);

    const glm::mat4 rotation_matrix =
        glm::mat4_cast(glm::quat(glm::radians(rotation)));

    const glm::mat4 scale_matrix =
        glm::scale(glm::mat4(1.0f), scale);

    return translation_matrix * rotation_matrix * scale_matrix;
  }

  void Reset() {
    position = glm::vec3(0.0f);
    rotation = glm::vec3(0.0f);
    scale = glm::vec3(1.0f);
  }
};

}  // namespace renderer

#endif  // RENDERER_SCENE_TRANSFORM_H_