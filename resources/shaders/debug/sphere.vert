#version 460 core

layout(location = 0) in vec3 a_position;

uniform mat4 u_model;
uniform mat4 u_view_projection;

out vec3 v_world_position;
out vec3 v_normal;

void main() {
    vec4 world_position = u_model * vec4(a_position, 1.0);

    v_world_position = world_position.xyz;

    // Position equals normal for a unit sphere.
    v_normal = normalize(mat3(u_model) * a_position);

    gl_Position = u_view_projection * world_position;
}