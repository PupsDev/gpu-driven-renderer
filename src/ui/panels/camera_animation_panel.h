#pragma once

#include "camera/camera.h"
#include "camera/camera_animation.h"
#include "animation/animation_player.h"

namespace renderer {

    class CameraAnimationPanel {
    public:
        void Draw(
                Camera& camera,
                CameraAnimation& animation,
                AnimationPlayer& player,
                bool& animation_enabled);

    private:
        void DrawPlaybackControls(
                CameraAnimation& animation,
                AnimationPlayer& player,
                bool& animation_enabled);

        void DrawTimeline(
                CameraAnimation& animation,
                AnimationPlayer& player,
                bool& animation_enabled);

        void DrawKeyframes(
                Camera& camera,
                CameraAnimation& animation,
                AnimationPlayer& player,
                bool& animation_enabled);

        float keyframe_time_ = 0.0f;
        float keyframe_interval_ = 2.0f;
    };

} // namespace renderer