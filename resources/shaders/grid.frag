#version 460 core

in vec3 v_near_point;
in vec3 v_far_point;

layout(location = 0) out vec4 frag_color;

uniform mat4 u_view_projection;
uniform vec3 u_camera_position;

float Grid(vec2 position, float spacing) {
  vec2 coordinate = position / spacing;
  vec2 derivative = max(fwidth(coordinate), vec2(1e-6));

  vec2 grid = abs(fract(coordinate - 0.5) - 0.5)
              / derivative;

  return 1.0 - min(min(grid.x, grid.y), 1.0);
}

void main() {
  vec3 direction = v_far_point - v_near_point;

  if (abs(direction.y) < 1e-6) {
    discard;
  }

  float t = -v_near_point.y / direction.y;

  if (t <= 0.0 || t >= 1.0) {
    discard;
  }

  vec3 position = v_near_point + t * direction;

  // Minor and major grid lines.
  float minor_grid = Grid(position.xz, 1.0);
  float major_grid = Grid(position.xz, 10.0);

  float alpha = max(minor_grid * 0.2,
                    major_grid * 0.5);

  vec3 color = vec3(0.55);

  // X axis: red.
  if (abs(position.z) < fwidth(position.z)) {
    color = vec3(0.8, 0.15, 0.15);
    alpha = 0.8;
  }

  // Z axis: blue.
  if (abs(position.x) < fwidth(position.x)) {
    color = vec3(0.15, 0.3, 0.8);
    alpha = 0.8;
  }

  // Fade with distance.
  float distance_to_camera =
      length(position - u_camera_position);

  float fade = 1.0 -
      smoothstep(20.0, 200.0, distance_to_camera);

  alpha *= fade;

  if (alpha < 0.001) {
    discard;
  }

  // Compute the actual depth of the ground intersection.
  vec4 clip = u_view_projection * vec4(position, 1.0);

  gl_FragDepth = 0.5 * (clip.z / clip.w) + 0.5;

  frag_color = vec4(color, alpha);
}