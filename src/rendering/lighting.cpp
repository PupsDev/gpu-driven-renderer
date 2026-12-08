#include "rendering/lighting.h"

#include <string>

#include "graphics/shader.h"
#include "scene/lighting.h"

namespace renderer {

namespace {

constexpr int kMaxLights = 16;

}  // namespace

void UploadLighting(Shader& shader,
                    const Lighting& lighting) {
  shader.SetVec3("u_ambient_color",
                 lighting.ambient_color);

  shader.SetFloat("u_ambient_intensity",
                  lighting.ambient_intensity);

  int light_count = 0;

  for (const Light& light : lighting.lights) {
    if (!light.enabled) {
      continue;
    }

    if (light_count >= kMaxLights) {
      break;
    }

    const std::string prefix =
        "u_lights[" + std::to_string(light_count) + "].";

    shader.SetInt(prefix + "type",
                  static_cast<int>(light.type));

    shader.SetVec3(prefix + "position", light.position);
    shader.SetVec3(prefix + "direction", light.direction);
    shader.SetVec3(prefix + "color", light.color);

    shader.SetFloat(prefix + "intensity", light.intensity);
    shader.SetFloat(prefix + "range", light.range);

    shader.SetFloat(prefix + "inner_angle",
                    light.inner_angle);

    shader.SetFloat(prefix + "outer_angle",
                    light.outer_angle);

    ++light_count;
  }

  shader.SetInt("u_light_count", light_count);
}

}  // namespace renderer