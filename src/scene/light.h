#ifndef RENDERER_SCENE_LIGHT_H_
#define RENDERER_SCENE_LIGHT_H_

#include <glm/glm.hpp>

namespace renderer {

enum class LightType {
  kDirectional = 0,
  kPoint = 1,
  kSpot = 2
};

struct Light {
  LightType type = LightType::kDirectional;

  glm::vec3 position{0.0f, 5.0f, 0.0f};
  glm::vec3 direction{-1.0f, -1.0f, -1.0f};
  glm::vec3 color{1.0f};

  float intensity = 1.0f;
  float range = 10.0f;

  float inner_angle = 20.0f;
  float outer_angle = 30.0f;

  bool enabled = true;
};

}  // namespace renderer

#endif  // RENDERER_SCENE_LIGHT_H_