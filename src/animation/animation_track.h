#pragma once

#include "keyframe.h"
#include "interpolation.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace renderer {

    template<
            typename T,
            typename Interpolator = LinearInterpolation>
    class AnimationTrack {
    public:
        using Key = Keyframe<T>;

        void AddKeyframe(float time, const T& value) {
            if (!std::isfinite(time) || time < 0.0f)
                throw std::invalid_argument("Invalid time");

            auto it = std::lower_bound(
                    keyframes_.begin(),
                    keyframes_.end(),
                    time,
                    [](const Key& k, float t) {
                        return k.time < t;
                    });

            if (it != keyframes_.end() &&
                it->time == time) {
                it->value = value;
            } else {
                keyframes_.insert(it, Key{time, value});
            }
        }

        [[nodiscard]] T Evaluate(float time) const {
            if (keyframes_.empty())
                throw std::runtime_error("Empty animation track");

            if (time <= keyframes_.front().time)
                return keyframes_.front().value;

            if (time >= keyframes_.back().time)
                return keyframes_.back().value;

            auto it = std::upper_bound(
                    keyframes_.begin(),
                    keyframes_.end(),
                    time,
                    [](float t, const Key& k) {
                        return t < k.time;
                    });

            const auto& b = *it;
            const auto& a = *(it - 1);

            const float t =
                    (time - a.time) / (b.time - a.time);

            return interpolate_(a.value, b.value, t);
        }

        [[nodiscard]] float Duration() const {
            return keyframes_.empty()
                   ? 0.0f
                   : keyframes_.back().time;
        }

        [[nodiscard]] bool Empty() const {
            return keyframes_.empty();
        }

        void Clear() {
            keyframes_.clear();
        }

        [[nodiscard]] const auto& keyframes() const {
            return keyframes_;
        }

    private:
        std::vector<Key> keyframes_;
        Interpolator interpolate_;
    };

}