#pragma once

#include <algorithm>
#include <cmath>

namespace renderer {

    enum class PlaybackState {
        Stopped,
        Playing,
        Paused
    };

    class AnimationPlayer {
    public:
        void Play() {
            state_ = PlaybackState::Playing;
        }

        void Pause() {
            state_ = PlaybackState::Paused;
        }

        void Stop() {
            state_ = PlaybackState::Stopped;
            time_ = 0.0f;
        }

        void Seek(float time) {
            time_ = std::clamp(time, 0.0f, duration_);
        }

        void Update(float dt) {
            if (state_ != PlaybackState::Playing)
                return;

            if (duration_ <= 0.0f) {
                Stop();
                return;
            }

            time_ += std::max(dt, 0.0f) * speed_;

            if (time_ >= duration_) {
                if (loop_) {
                    time_ = std::fmod(time_, duration_);
                } else {
                    time_ = duration_;
                    state_ = PlaybackState::Paused;
                }
            }
        }

        void set_duration(float duration) {
            duration_ = std::max(duration, 0.0f);
            Seek(time_);
        }

        void set_speed(float speed) {
            speed_ = std::max(speed, 0.0f);
        }

        void set_loop(bool loop) {
            loop_ = loop;
        }

        float time() const { return time_; }
        float duration() const { return duration_; }
        float speed() const { return speed_; }
        bool loop() const { return loop_; }

        PlaybackState state() const {
            return state_;
        }

    private:
        float time_ = 0.0f;
        float duration_ = 0.0f;
        float speed_ = 1.0f;

        bool loop_ = false;

        PlaybackState state_ = PlaybackState::Stopped;
    };

}