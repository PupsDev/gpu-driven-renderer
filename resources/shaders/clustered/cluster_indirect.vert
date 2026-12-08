#version 460 core

layout(location = 0) in vec3 a_position;

uniform mat4 u_model;
uniform mat4 u_view;
uniform mat4 u_projection;

out vec3 v_world_position;
flat out uint v_cluster_id;

void main() {
  vec4 position = u_model * vec4(a_position, 1.0);

  v_world_position = position.xyz;
  v_cluster_id = uint(gl_BaseInstance);

  gl_Position = u_projection * u_view * position;
}