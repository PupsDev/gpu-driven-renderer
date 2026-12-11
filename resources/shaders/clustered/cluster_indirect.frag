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

flat in uint v_cluster_id;

uniform bool u_show_cluster_colors;
uniform bool u_show_triangle_colors;

vec3 EvaluateLight(
    Light light,
    vec3 position,
    vec3 normal) {
  vec3 L;
  float attenuation = 1.0;

  if (light.type == 0) {
    L = -light.direction /
        max(length(light.direction), 1e-6);
  } else {
    vec3 offset = light.position - position;

    float distance = length(offset);

    L = offset / max(distance, 1e-6);

    attenuation =
        1.0 / max(distance * distance, 0.01);

    float range = max(light.range, 1e-6);

    attenuation *= 1.0 -
        smoothstep(0.8 * range, range, distance);
  }

  if (light.type == 2) {
    vec3 direction = -light.direction /
        max(length(light.direction), 1e-6);

    float theta = dot(L, direction);

    float inner = cos(radians(light.inner_angle));
    float outer = cos(radians(light.outer_angle));

    attenuation *= smoothstep(
        outer, max(inner, outer + 1e-6), theta);
  }

  float diffuse = max(dot(normal, L), 0.0);

  return light.color *
         light.intensity *
         diffuse *
         attenuation;
}
vec3 GetRandomColor(uint id) {
    id ^= id >> 16u;
    id *= 0x7feb352du;
    id ^= id >> 15u;
    id *= 0x846ca68bu;
    id ^= id >> 16u;

    vec3 color = vec3(
        float(id & 255u),
        float((id >> 8u) & 255u),
        float((id >> 16u) & 255u)
    );

    return vec3(0.25) + 0.75 * color / 255.0;
}
void main() {

    vec3 base_color = vec3(0.8);

    if (u_show_triangle_colors) {
        base_color = GetRandomColor(uint(gl_PrimitiveID));
    } else if (u_show_cluster_colors) {
        base_color = GetRandomColor(v_cluster_id);
    }

  vec3 N = cross(
      dFdx(v_world_position),
      dFdy(v_world_position));

  vec3 normal = N / max(length(N), 1e-12);

  vec3 illumination =
      u_ambient_color * u_ambient_intensity;

  for (int i = 0; i < u_light_count; ++i) {
    illumination += EvaluateLight(
        u_lights[i],
        v_world_position,
        normal);
  }

  frag_color = vec4(
      base_color * illumination, 1.0);
}