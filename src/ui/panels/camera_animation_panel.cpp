#include "ui/panels/camera_animation_panel.h"

#include <imgui.h>

namespace renderer {

    void CameraAnimationPanel::Draw(
            Camera& camera,
            CameraAnimation& animation,
            AnimationPlayer& player,
            bool& animation_enabled)
    {
        if (!ImGui::CollapsingHeader("Camera Animation"))
            return;

        ImGui::PushID("CameraAnimation");

        if (ImGui::Checkbox("Enabled", &animation_enabled)) {
            if (!animation_enabled) {
                player.Pause();
                camera.ClearPoseOverride();
            }
        }

        DrawPlaybackControls(
                animation, player, animation_enabled);

        ImGui::Separator();

        DrawTimeline(
                animation, player, animation_enabled);

        ImGui::Separator();

        DrawKeyframes(
                camera, animation, player, animation_enabled);

        ImGui::PopID();
    }
    void CameraAnimationPanel::DrawPlaybackControls(
            CameraAnimation& animation,
            AnimationPlayer& player,
            bool& animation_enabled)
    {
        ImGui::TextUnformatted("Playback");

        ImGui::BeginDisabled(animation.Empty());

        const bool playing =
                player.state() == PlaybackState::Playing;

        if (ImGui::Button(playing ? "Pause" : "Play")) {
            if (playing) {
                player.Pause();
            } else {
                animation_enabled = true;

                player.set_duration(animation.Duration());

                if (player.time() >= player.duration()) {
                    player.Seek(0.0f);
                }

                player.Play();
            }
        }

        ImGui::SameLine();

        if (ImGui::Button("Stop")) {
            player.Stop();
        }

        ImGui::SameLine();

        if (ImGui::Button("Restart")) {
            animation_enabled = true;
            player.Seek(0.0f);
            player.Play();
        }

        ImGui::EndDisabled();

        bool loop = player.loop();

        if (ImGui::Checkbox("Loop", &loop)) {
            player.set_loop(loop);
        }

        float speed = player.speed();

        if (ImGui::SliderFloat(
                "Speed",
                &speed,
                0.1f, 4.0f, "%.2fx")) {
            player.set_speed(speed);
        }
    }
    void CameraAnimationPanel::DrawTimeline(
            CameraAnimation& animation,
            AnimationPlayer& player,
            bool& animation_enabled)
    {
        ImGui::TextUnformatted("Timeline");

        float time = player.time();
        const float duration = animation.Duration();

        ImGui::BeginDisabled(animation.Empty());

        if (ImGui::SliderFloat(
                "##Timeline",
                &time,
                0.0f,
                duration,
                "%.2f s")) {

            player.Pause();
            player.Seek(time);

            animation_enabled = true;
        }

        ImGui::EndDisabled();

        ImGui::Text(
                "%.2f / %.2f seconds",
                player.time(),
                duration);
    }
    void CameraAnimationPanel::DrawKeyframes(
            Camera& camera,
            CameraAnimation& animation,
            AnimationPlayer& player,
            bool& animation_enabled)
    {
        ImGui::Text(
                "Keyframes: %zu",
                animation.KeyframeCount());

        ImGui::DragFloat(
                "Keyframe time",
                &keyframe_time_,
                0.1f, 0.0f, 3600.0f,
                "%.2f s");

        ImGui::DragFloat(
                "Keyframe interval",
                &keyframe_interval_,
                0.1f, 0.1f, 60.0f,
                "%.2f s");

        if (ImGui::Button("Capture current camera")) {
            animation.AddKeyframe(
                    keyframe_time_,
                    camera.GetPose());

            player.set_duration(
                    animation.Duration());

            keyframe_time_ += keyframe_interval_;
        }

        ImGui::SameLine();

        if (ImGui::Button("Clear")) {
            animation.Clear();

            player.Stop();
            player.set_duration(0.0f);

            animation_enabled = false;
            keyframe_time_ = 0.0f;
        }

        ImGui::Separator();

        const auto& keys =
                animation.position_track().keyframes();

        for (size_t i = 0; i < keys.size(); ++i) {
            ImGui::PushID(static_cast<int>(i));

            const auto& key = keys[i];

            ImGui::Text(
                    "Keyframe %zu | %.2f s",
                    i, key.time);

            ImGui::SameLine();

            if (ImGui::SmallButton("Go to")) {
                player.Pause();
                player.Seek(key.time);

                animation_enabled = true;
            }

            ImGui::PopID();
        }
    }

} // namespace renderer