#ifndef RENDERER_RENDERING_RENDER_CONTEXT_H_
#define RENDERER_RENDERING_RENDER_CONTEXT_H_

namespace renderer {

class Scene;
class Camera;
class AssetManager;
struct RenderSettings;

struct RenderContext {
  const Scene& scene;
  const Camera& camera;
  const RenderSettings& settings;
  const AssetManager& assets;

  int framebuffer_width;
  int framebuffer_height;

  float delta_time;
};

}  // namespace renderer

#endif  // RENDERER_RENDERING_RENDER_CONTEXT_H_