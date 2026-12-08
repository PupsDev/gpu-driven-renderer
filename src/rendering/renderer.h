#ifndef RENDERER_RENDERING_RENDERER_H_
#define RENDERER_RENDERING_RENDERER_H_

namespace renderer {
struct RenderStatistics;
struct RenderContext;
class ShaderLibrary;
class Renderer {
 public:
  explicit Renderer(ShaderLibrary& shader_library)
      : shader_library_(shader_library) {}
  virtual ~Renderer() = default;
  virtual void Render(const RenderContext& context,
                      RenderStatistics& statistics) = 0;

 protected:
  ShaderLibrary& shader_library_;
};

}  // namespace renderer

#endif  // RENDERER_RENDERING_RENDERER_H_