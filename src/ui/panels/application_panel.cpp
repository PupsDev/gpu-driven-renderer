#include "ui/panels/application_panel.h"

#include <imgui.h>
#include <ui/widgets/fixed_panel.h>

#include "application/application_settings.h"
#include "camera/camera.h"
#include "camera/camera_animation.h"
#include "animation/animation_player.h"
#include "camera/camera_animation_controller.h"

#include <imgui.h>
#include <exception>
#include <string>

namespace renderer {
    void DrawPartitioningPanel(
            PartitionSettings& settings) {

        if (ImGui::CollapsingHeader(
                "Partition",
                ImGuiTreeNodeFlags_DefaultOpen)) {

            auto& partition = settings;

            ImGui::SliderInt(
                    "Target cluster size",
                    &partition.target_cluster_size,
                    32, 1024);

            ImGui::Checkbox(
                    "Connect graph",
                    &partition.connect_graph);

            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip(
                        "Connect disconnected components "
                        "using proximity-based virtual edges.");
            }

            ImGui::SliderFloat(
                    "Imbalance tolerance",
                    &partition.imbalance_tolerance,
                    1.0f, 1.5f, "%.3f");

            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip(
                        "Maximum permitted imbalance relative "
                        "to the ideal partition size.");
            }

            ImGui::Separator();

            if (ImGui::TreeNode("Advanced settings")) {

                ImGui::InputInt(
                        "Seed",
                        &partition.seed);

                ImGui::SliderInt(
                        "Refinement iterations",
                        &partition.refinement_iterations,
                        1, 100);

                ImGui::SliderInt(
                        "Number of cuts",
                        &partition.number_of_cuts,
                        1, 16);

                ImGui::TreePop();
            }
        }

    }
    void DrawAnimationPanel(
            Camera& camera,
            CameraAnimationController& controller) {

        if (!ImGui::CollapsingHeader("Camera Animation")) {
            return;
        }

        ImGui::PushID("CameraAnimation");

        // ==================================================
        // Recording
        // ==================================================

        ImGui::TextUnformatted("Recording");

        if (controller.recording()) {

            if (ImGui::Button("Stop recording")) {
                controller.StopRecording(camera);
            }

        } else {

            if (ImGui::Button("Start recording")) {
                controller.StartRecording(camera);
            }

            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip(
                        "Replaces the current animation");
            }
        }

        if (controller.recording()) {
            ImGui::TextColored(
                    ImVec4(1.0f, 0.2f, 0.2f, 1.0f),
                    "REC %.2f s",
                    controller.recording_time());
        }

        ImGui::BeginDisabled(controller.recording());

        float sample_rate = controller.sample_rate();

        if (ImGui::SliderFloat(
                "Sample rate",
                &sample_rate,
                10.0f, 120.0f, "%.0f Hz")) {
            controller.SetSampleRate(sample_rate);
        }

        ImGui::Separator();

        // ==================================================
        // Manual keyframes
        // ==================================================

        ImGui::TextUnformatted("Manual keyframes");

        float interval = controller.keyframe_interval();

        if (ImGui::SliderFloat(
                "Interval",
                &interval,
                0.1f, 10.0f, "%.2f s")) {
            controller.SetKeyframeInterval(interval);
        }

        ImGui::BeginDisabled(controller.playing());

        if (ImGui::Button("Capture camera")) {
            controller.CaptureKeyframe(camera);
        }

        ImGui::EndDisabled();

        ImGui::SameLine();

        if (ImGui::Button("Clear")) {
            controller.Clear();
        }

        ImGui::Text(
                "Keyframes: %zu",
                controller.keyframe_count());

        ImGui::Text(
                "Duration: %.2f s",
                controller.duration());

        ImGui::Separator();

        // ==================================================
        // Playback
        // ==================================================

        ImGui::TextUnformatted("Playback");

        ImGui::BeginDisabled(controller.empty());

        bool enabled = controller.enabled();

        if (ImGui::Checkbox("Enabled", &enabled)) {
            controller.SetEnabled(enabled);
        }

        ImGui::BeginDisabled(controller.duration() <= 0.0f);

        if (ImGui::Button(
                controller.playing() ? "Pause" : "Play")) {

            if (controller.playing()) {
                controller.Pause();
            } else {
                controller.Play();
            }
        }

        ImGui::SameLine();

        if (ImGui::Button("Stop")) {
            controller.Stop();
        }

        ImGui::SameLine();

        if (ImGui::Button("Restart")) {
            controller.Seek(0.0f);
            controller.Play();
        }

        bool loop = controller.loop();

        if (ImGui::Checkbox("Loop", &loop)) {
            controller.SetLoop(loop);
        }

        float speed = controller.speed();

        if (ImGui::SliderFloat(
                "Speed", &speed,
                0.1f, 4.0f, "%.2fx")) {
            controller.SetSpeed(speed);
        }

        float time = controller.time();

        if (ImGui::SliderFloat(
                "Time",
                &time,
                0.0f,
                controller.duration(),
                "%.2f s")) {
            controller.Seek(time);
        }

        ImGui::EndDisabled(); // Positive duration.
        ImGui::EndDisabled(); // Non-empty animation.

        ImGui::Separator();

        // ==================================================
        // Serialization
        // ==================================================

        ImGui::TextUnformatted("File");

        static char path[512] = "animation.camera.json";
        static std::string status;
        static bool io_error = false;

        ImGui::InputText("Path", path, sizeof(path));

        ImGui::BeginDisabled(controller.empty());

        if (ImGui::Button("Save")) {
            try {
                controller.Save(path);

                status = "Animation saved";
                io_error = false;

            } catch (const std::exception& e) {
                status = e.what();
                io_error = true;
            }
        }

        ImGui::EndDisabled();

        ImGui::SameLine();

        if (ImGui::Button("Load")) {
            try {
                controller.Load(path);

                status = "Animation loaded";
                io_error = false;

            } catch (const std::exception& e) {
                status = e.what();
                io_error = true;
            }
        }

        if (!status.empty()) {
            ImGui::TextColored(
                    io_error
                    ? ImVec4(1.0f, 0.3f, 0.3f, 1.0f)
                    : ImVec4(0.3f, 0.9f, 0.4f, 1.0f),
                    "%s", status.c_str());
        }

        ImGui::EndDisabled(); // Recording.
        ImGui::PopID();
    }
    void DrawApplicationPanel(
            ApplicationSettings& settings,
            Camera& camera,
            CameraAnimationController& animation,
            const PanelRect& rect) {

        if (BeginFixedPanel("Application", rect)) {

            if (ImGui::CollapsingHeader(
                    "Performance",
                    ImGuiTreeNodeFlags_DefaultOpen)) {

                ImGui::Checkbox("VSync", &settings.vsync);

                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip(
                            "Synchronize frame presentation with "
                            "the monitor refresh rate.");
                }

                ImGui::TextDisabled(
                        "%s",
                        settings.vsync
                        ? "VSync enabled"
                        : "VSync disabled");
            }

            DrawPartitioningPanel(settings.partitioning);

            DrawAnimationPanel(
                    camera,
                    animation);
        }

        ImGui::End();
    }

}  // namespace renderer
