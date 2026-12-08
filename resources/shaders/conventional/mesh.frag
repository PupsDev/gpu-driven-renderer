#version 460 core

#define MAX_LIGHTS 16

struct Light {
  int type;

  vec3 position;
  vec3 direction;
  vec3 color;

  float intensity;
  float range;

  float inner_angle;
  float outer_angle;
};

in vec3 v_world_position;

layout(location = 0) out vec4 frag_color;

uniform Light u_lights[MAX_LIGHTS];
uniform int u_light_count;

uniform vec3 u_ambient_color;
uniform float u_ambient_intensity;

vec3 EvaluateLight(Light light, vec3 position, vec3 normal) {
  vec3 L;
  float attenuation = 1.0;

  if (light.type == 0) {
    // Directional light.
    L = normalize(-light.direction);
  } else {
    // Point or spot light.
    vec3 offset = light.position - position;
    float distance = length(offset);

    L = offset / max(distance, 1e-6);

    attenuation = 1.0 / max(distance * distance, 0.01);

    // Smooth range cutoff.
    attenuation *= 1.0 -
        smoothstep(0.8 * light.range, light.range, distance);
  }

  if (light.type == 2) {
    // Spotlight cone.
    float theta = dot(L, normalize(-light.direction));

    float inner = cos(radians(light.inner_angle));
    float outer = cos(radians(light.outer_angle));

    attenuation *= smoothstep(outer, inner, theta);
  }

  float diffuse = max(dot(normal, L), 0.0);

  return light.color * light.intensity
         * diffuse * attenuation;
}

void main() {
  vec3 normal = normalize(
      cross(dFdx(v_world_position),
            dFdy(v_world_position)));

  vec3 illumination =
      u_ambient_color * u_ambient_intensity;

  for (int i = 0; i < u_light_count; ++i) {
    illumination += EvaluateLight(
        u_lights[i], v_world_position, normal);
  }

  vec3 base_color = vec3(0.8);

  frag_color = vec4(base_color * illumination, 1.0);
}