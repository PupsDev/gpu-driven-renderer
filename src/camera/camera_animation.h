#pragma once

#include "animation/animation_track.h"
#include "animation/interpolation.h"
#include "camera/camera_pose.h"

namespace renderer {

    class CameraAnimation {
    public:
        void AddKeyframe(float time, const CameraPose& pose);

        void Clear();

        [[nodiscard]] CameraPose Evaluate(float time) const;

        [[nodiscard]] float Duration() const;

        [[nodiscard]] bool Empty() const;

        [[nodiscard]] std::size_t KeyframeCount() const;

        [[nodiscard]] const auto& position_track() const {
            return position_track_;
        }

        [[nodiscard]] const auto& orientation_track() const {
            return orientation_track_;
        }

        [[nodiscard]] const auto& fov_track() const {
            return fov_track_;
        }

    private:
        AnimationTrack<glm::vec3> position_track_;

        AnimationTrack<
                glm::quat,
                QuaternionInterpolation
        > orientation_track_;

        AnimationTrack<float> fov_track_;
    };

} // namespace renderer