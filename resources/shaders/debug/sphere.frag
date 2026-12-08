#version 460 core

in vec3 v_world_position;
in vec3 v_normal;

uniform vec3 u_camera_position;
uniform vec3 u_color;

uniform float u_opacity;
uniform float u_rim_strength;
uniform float u_fresnel_power;

out vec4 frag_color;

void main() {
    vec3 N = normalize(v_normal);
    vec3 V = normalize(u_camera_position - v_world_position);

    // Camera-facing illumination.
    float diffuse = abs(dot(N, V));

    // Smooth shading.
    vec3 color = u_color * (0.25 + 0.75 * diffuse);

    // Fresnel effect.
    float fresnel = pow(
        1.0 - clamp(diffuse, 0.0, 1.0),
        u_fresnel_power
    );

    color = mix(color, u_color, fresnel);

    // More opaque near the silhouette.
    float alpha = clamp(
        u_opacity + fresnel * u_rim_strength,
        0.0, 1.0
    );

    frag_color = vec4(color, alpha);
}