#ifndef RENDERER_RENDERING_RENDER_SETTINGS_H_
#define RENDERER_RENDERING_RENDER_SETTINGS_H_

namespace renderer {

enum class RenderMode { kConventional, kClustered, kHlod };

enum class SphereDisplayMode { kWireframe, kSolid, kTransparent };
enum class ClusterSubmissionMode {
  kDirect,
  kIndirectCpu,
  kIndirectGpu,
  kIndirectGpuPooled,
  kIndirectGpuScene,
  kIndirectGpuResident
};

struct ClusterRenderSettings {
  bool show_cluster_colors = true;
  bool show_triangle_colors = false;
  bool frustum_culling = true;

  ClusterSubmissionMode submission_mode = ClusterSubmissionMode::kDirect;

  bool show_bounding_spheres = false;
  bool show_culled_spheres = false;

  bool collect_gpu_statistics = true;

  SphereDisplayMode sphere_display_mode = SphereDisplayMode::kTransparent;

  float sphere_opacity = 0.2f;
  float sphere_rim_strength = 0.6f;
  float sphere_fresnel_power = 2.0f;
};
struct RenderSettings {
  RenderMode mode = RenderMode::kConventional;

  bool wireframe = false;

  bool show_grid = true;
  bool show_bounding_boxes = false;
  bool show_scene_bounds = false;
  bool debug_xray = false;

  ClusterRenderSettings clustered;
};

}  // namespace renderer

#endif