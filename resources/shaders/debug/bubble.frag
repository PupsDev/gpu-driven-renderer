#version 460 core

in vec3 v_world_position;
in vec3 v_world_normal;

uniform vec3 u_camera_position;
uniform vec3 u_color;
uniform float u_opacity;
uniform float u_fresnel_power;
uniform float u_rim_strength;

out vec4 frag_color;

void main() {
    vec3 N = normalize(v_world_normal);

    vec3 V = normalize(
        u_camera_position - v_world_position
    );

    float fresnel = pow(
        1.0 - abs(dot(N, V)),
        u_fresnel_power
    );

    float alpha = clamp(
        u_opacity + fresnel * u_rim_strength,
        0.0, 1.0
    );

    vec3 color = mix(
        u_color,
        vec3(1.0),
        fresnel * 0.35
    );

    frag_color = vec4(color, alpha);
}