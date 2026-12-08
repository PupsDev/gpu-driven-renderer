#ifndef RENDERER_RENDERING_LIGHTING_H_
#define RENDERER_RENDERING_LIGHTING_H_

namespace renderer {

class Shader;
struct Lighting;

void UploadLighting(Shader& shader,
                    const Lighting& lighting);

}  // namespace renderer

#endif  // RENDERER_RENDERING_LIGHTING_H_