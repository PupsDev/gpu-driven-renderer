#version 460 core

layout(location = 0) in vec3 a_position;

// ============================================================
// GPU structures.
// ============================================================

struct GpuInstance {
    mat4 model;

    uint first_cluster;
    uint cluster_count;
    uint first_index;
    int base_vertex;

    uint first_command;
    float max_scale;
    uint padding0;
    uint padding1;
};

struct GpuDrawData {
    uint instance_id;
    uint cluster_id;
};

// ============================================================
// Storage buffers.
// ============================================================

layout(std430, binding = 3) readonly buffer InstanceBuffer {
    GpuInstance instances[];
};

layout(std430, binding = 5) readonly buffer DrawDataBuffer {
    GpuDrawData draws[];
};

// ============================================================
// Uniforms.
// ============================================================

uniform mat4 u_view;
uniform mat4 u_projection;

// ============================================================
// Vertex outputs.
// ============================================================

out vec3 v_world_position;

flat out uint v_cluster_id;

// ============================================================
// Vertex processing.
// ============================================================

void main() {
    // Identify the current indirect draw.
    uint draw_id = uint(gl_BaseInstance);

    // Retrieve draw metadata.
    GpuDrawData draw_data = draws[draw_id];

    // Retrieve the instance transformation.
    GpuInstance instance =
        instances[draw_data.instance_id];

    // Transform the vertex.
    vec4 world_position =
        instance.model * vec4(a_position, 1.0);

    v_world_position = world_position.xyz;

    // Preserve local cluster coloring.
    v_cluster_id = draw_data.cluster_id;

    gl_Position =
        u_projection * u_view * world_position;
}