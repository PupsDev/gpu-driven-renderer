#ifndef RENDERER_SCENE_LIGHTING_H_
#define RENDERER_SCENE_LIGHTING_H_

#include <glm/glm.hpp>

#include <vector>

#include "scene/light.h"

namespace renderer {

struct Lighting {
  glm::vec3 ambient_color{1.0f};
  float ambient_intensity = 0.15f;

  std::vector<Light> lights;
};

}  // namespace renderer

#endif  // RENDERER_SCENE_LIGHTING_H_