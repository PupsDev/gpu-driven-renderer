#version 460 core

out vec3 v_near_point;
out vec3 v_far_point;

uniform mat4 u_inverse_view_projection;

const vec2 vertices[3] = vec2[](
    vec2(-1.0, -1.0),
    vec2( 3.0, -1.0),
    vec2(-1.0,  3.0)
);

vec3 Unproject(vec2 position, float depth) {
  vec4 p = u_inverse_view_projection *
           vec4(position, depth, 1.0);

  return p.xyz / p.w;
}

void main() {
  vec2 position = vertices[gl_VertexID];

  v_near_point = Unproject(position, -1.0);
  v_far_point = Unproject(position, 1.0);

  gl_Position = vec4(position, 0.0, 1.0);
}