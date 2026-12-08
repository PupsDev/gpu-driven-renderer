#ifndef RENDERER_RENDERING_CLUSTERED_CLUSTER_RENDERER_H_
#define RENDERER_RENDERING_CLUSTERED_CLUSTER_RENDERER_H_

#include <optional>
#include <vector>

#include "graphics/async_readback_buffer.h"
#include "graphics/buffer.h"
#include "graphics/indirect_draw_buffer.h"
#include "rendering/clustered/gpu_culling_statistics.h"
#include "rendering/gpu_scene/gpu_scene.h"
#include "rendering/renderer.h"

namespace renderer {

class ClusterRenderer : public Renderer {
 public:
  explicit ClusterRenderer(ShaderLibrary& shader_library);

  void Render(const RenderContext& context,
              RenderStatistics& statistics) override;

 private:
  void RenderDirect(const RenderContext& context, RenderStatistics& statistics);
  void RenderIndirectGpu(const RenderContext& context,
                         RenderStatistics& statistics);
  void RenderIndirectCpu(const RenderContext& context,
                         RenderStatistics& statistics);

  void RenderIndirectGpuPooled(const RenderContext& context,
                               RenderStatistics& statistics);
  void RenderIndirectGpuScene(const RenderContext& context,
                              RenderStatistics& statistics);

  // CPU indirect rendering resources.
  IndirectDrawBuffer indirect_draw_buffer_;
  std::vector<DrawElementsIndirectCommand> commands_;

  // GPU indirect rendering resources.
  IndirectDrawBuffer gpu_indirect_draw_buffer_;

  AsyncReadbackBuffer gpu_statistics_readback_{sizeof(GpuCullingStatistics)};

  std::optional<GpuCullingStatistics> last_gpu_statistics_;
  std::uint64_t statistics_frame_counter_ = 0;

  GpuScene gpu_scene_;
};

}  // namespace renderer

#endif  // RENDERER_RENDERING_CLUSTERED_CLUSTER_RENDERER_H_