#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace renderer {

    struct LinearInterpolation {
        template<typename T>
        [[nodiscard]] T operator()(
                const T& a,
                const T& b,
                float t) const
        {
            return a * (1.0f - t) + b * t;
        }
    };

    struct QuaternionInterpolation {
        [[nodiscard]] glm::quat operator()(
                const glm::quat& a,
                const glm::quat& b,
                float t) const
        {
            return glm::normalize(glm::slerp(a, b, t));
        }
    };

    struct StepInterpolation {
        template<typename T>
        [[nodiscard]] T operator()(
                const T& a,
                const T& b,
                float t) const
        {
            return t < 1.0f ? a : b;
        }
    };

} // namespace renderer