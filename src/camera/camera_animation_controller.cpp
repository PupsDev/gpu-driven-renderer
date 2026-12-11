#include "camera/camera_animation_controller.h"

#include "camera/camera.h"
#include "camera/camera_animation_io.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace renderer {

    void CameraAnimationController::Update(
            Camera& camera,
            float delta_time) {

        if (recording_) {
            UpdateRecording(camera, delta_time);
            return;
        }

        if (!enabled_ || animation_.Empty()) {
            camera.ClearPoseOverride();
            return;
        }

        player_.Update(delta_time);

        camera.SetPose(
                animation_.Evaluate(player_.time()));
    }

// ====================================================
// Manual capture
// ====================================================

    void CameraAnimationController::CaptureKeyframe(
            const Camera& camera) {

        if (recording_ || playing()) {
            return;
        }

        const float time = animation_.Empty()
                           ? 0.0f
                           : animation_.Duration() + keyframe_interval_;

        animation_.AddKeyframe(time, camera.GetPose());

        player_.set_duration(animation_.Duration());
    }

    void CameraAnimationController::Clear() {
        if (recording_) {
            return;
        }

        animation_.Clear();

        player_.Stop();
        player_.set_duration(0.0f);

        enabled_ = false;
    }

// ====================================================
// Recording
// ====================================================

    void CameraAnimationController::StartRecording(
            Camera& camera) {

        if (recording_) {
            return;
        }

        player_.Stop();
        player_.set_duration(0.0f);

        enabled_ = false;

        camera.ClearPoseOverride();

        animation_.Clear();

        recording_time_ = 0.0f;
        last_capture_time_ = 0.0f;

        animation_.AddKeyframe(
                0.0f, camera.GetPose());

        recording_ = true;
    }

    void CameraAnimationController::StopRecording(
            const Camera& camera) {

        if (!recording_) {
            return;
        }

        animation_.AddKeyframe(
                recording_time_,
                camera.GetPose());

        recording_ = false;

        player_.set_duration(animation_.Duration());
        player_.Seek(0.0f);
    }

    void CameraAnimationController::UpdateRecording(
            const Camera& camera,
            float delta_time) {

        if (!std::isfinite(delta_time) ||
            delta_time <= 0.0f) {
            return;
        }

        recording_time_ += delta_time;

        const float interval = 1.0f / sample_rate_;

        if (recording_time_ - last_capture_time_ >= interval) {

            animation_.AddKeyframe(
                    recording_time_,
                    camera.GetPose());

            last_capture_time_ = recording_time_;
        }
    }

// ====================================================
// Playback
// ====================================================

    void CameraAnimationController::Play() {
        if (recording_ || animation_.Duration() <= 0.0f) {
            return;
        }

        enabled_ = true;

        player_.set_duration(animation_.Duration());

        if (player_.time() >= player_.duration()) {
            player_.Seek(0.0f);
        }

        player_.Play();
    }

    void CameraAnimationController::Pause() {
        player_.Pause();
    }

    void CameraAnimationController::Stop() {
        if (!recording_) {
            player_.Stop();
        }
    }

    void CameraAnimationController::Seek(float time) {
        if (recording_ || animation_.Empty() ||
            !std::isfinite(time)) {
            return;
        }

        player_.Pause();
        player_.Seek(time);

        enabled_ = true;
    }

// ====================================================
// Settings
// ====================================================

    void CameraAnimationController::SetEnabled(bool enabled) {
        if (recording_) {
            return;
        }

        enabled_ = enabled && !animation_.Empty();

        if (!enabled_) {
            player_.Pause();
        }
    }

    void CameraAnimationController::SetLoop(bool loop) {
        player_.set_loop(loop);
    }

    void CameraAnimationController::SetSpeed(float speed) {
        if (std::isfinite(speed)) {
            player_.set_speed(
                    std::clamp(speed, 0.01f, 10.0f));
        }
    }

    void CameraAnimationController::SetSampleRate(float rate) {
        if (!recording_ && std::isfinite(rate)) {
            sample_rate_ = std::clamp(rate, 1.0f, 240.0f);
        }
    }

    void CameraAnimationController::SetKeyframeInterval(
            float interval) {

        if (std::isfinite(interval)) {
            keyframe_interval_ =
                    std::clamp(interval, 0.01f, 3600.0f);
        }
    }

// ====================================================
// Serialization
// ====================================================

    void CameraAnimationController::Save(
            const std::filesystem::path& path) const {

        if (recording_) {
            throw std::logic_error(
                    "Stop recording before saving");
        }

        CameraAnimationIO::Save(path, animation_);
    }

    void CameraAnimationController::Load(
            const std::filesystem::path& path) {

        if (recording_) {
            throw std::logic_error(
                    "Stop recording before loading");
        }

        // Load before modifying the current animation.
        // If loading fails, the current animation is preserved.
        auto loaded = CameraAnimationIO::Load(path);

        player_.Stop();

        animation_ = std::move(loaded);

        player_.set_duration(animation_.Duration());

        enabled_ = false;
    }

} // namespace renderer