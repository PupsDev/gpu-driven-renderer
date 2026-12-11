#pragma once

#include <cstddef>
#include <filesystem>

#include "animation/animation_player.h"
#include "camera/camera_animation.h"

namespace renderer {

    class Camera;

    class CameraAnimationController {
    public:
        void Update(Camera& camera, float delta_time);

        // Manual capture.
        void CaptureKeyframe(const Camera& camera);
        void Clear();

        // Continuous recording.
        void StartRecording(Camera& camera);
        void StopRecording(const Camera& camera);

        // Playback.
        void Play();
        void Pause();
        void Stop();
        void Seek(float time);

        // Settings.
        void SetEnabled(bool enabled);
        void SetLoop(bool loop);
        void SetSpeed(float speed);
        void SetSampleRate(float rate);
        void SetKeyframeInterval(float interval);

        // Serialization.
        void Save(const std::filesystem::path& path) const;
        void Load(const std::filesystem::path& path);

        // State accessors.
        bool enabled() const { return enabled_; }
        bool recording() const { return recording_; }
        bool empty() const { return animation_.Empty(); }

        bool playing() const {
            return player_.state() == PlaybackState::Playing;
        }

        bool loop() const { return player_.loop(); }
        float speed() const { return player_.speed(); }
        float time() const { return player_.time(); }

        float duration() const {
            return animation_.Duration();
        }

        float recording_time() const {
            return recording_time_;
        }

        float sample_rate() const {
            return sample_rate_;
        }

        float keyframe_interval() const {
            return keyframe_interval_;
        }

        std::size_t keyframe_count() const {
            return animation_.KeyframeCount();
        }

        const CameraAnimation& animation() const {
            return animation_;
        }

    private:
        void UpdateRecording(
                const Camera& camera,
                float delta_time);

        CameraAnimation animation_;
        AnimationPlayer player_;

        bool enabled_ = false;
        bool recording_ = false;

        float recording_time_ = 0.0f;
        float last_capture_time_ = 0.0f;

        float sample_rate_ = 30.0f;
        float keyframe_interval_ = 2.0f;
    };

} // namespace renderer