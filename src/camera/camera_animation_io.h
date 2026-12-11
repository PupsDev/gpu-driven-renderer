#pragma once

#include <filesystem>

#include "camera/camera_animation.h"

namespace renderer {

    class CameraAnimationIO {
    public:
        static void Save(
                const std::filesystem::path& path,
                const CameraAnimation& animation);

        [[nodiscard]] static CameraAnimation Load(
                const std::filesystem::path& path);
    };

} // namespace renderer