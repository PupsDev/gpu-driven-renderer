#pragma once

namespace renderer {

    template<typename T>
    struct Keyframe {
        float time = 0.0f;
        T value{};
    };

}