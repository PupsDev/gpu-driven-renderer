#include "camera/camera_animation_io.h"

#include <nlohmann/json.hpp>

#include <cmath>
#include <fstream>
#include <stdexcept>

namespace renderer {

    using json = nlohmann::json;

    void CameraAnimationIO::Save(
            const std::filesystem::path& path,
            const CameraAnimation& animation) {

        json data;

        data["format"] = "camera_animation";
        data["version"] = 1;
        data["keyframes"] = json::array();

        for (const auto& key :
                animation.position_track().keyframes()) {

            const CameraPose pose = animation.Evaluate(key.time);

            data["keyframes"].push_back({
                                                {"time", key.time},
                                                {"position", {
                                                                 pose.position.x,
                                                                 pose.position.y,
                                                                 pose.position.z
                                                         }},
                                                {"orientation", {
                                                                 pose.orientation.w,
                                                                 pose.orientation.x,
                                                                 pose.orientation.y,
                                                                 pose.orientation.z
                                                         }},
                                                {"fov", pose.fov}
                                        });
        }

        std::ofstream file(path);

        if (!file) {
            throw std::runtime_error(
                    "Cannot open animation file: " + path.string());
        }

        file << data.dump(2);
        file.close();

        if (!file) {
            throw std::runtime_error(
                    "Failed to write animation: " + path.string());
        }
    }

    CameraAnimation CameraAnimationIO::Load(
            const std::filesystem::path& path) {

        std::ifstream file(path);

        if (!file) {
            throw std::runtime_error(
                    "Cannot open animation file: " + path.string());
        }

        json data;
        file >> data;

        if (data.at("format") != "camera_animation" ||
            data.at("version") != 1) {
            throw std::runtime_error(
                    "Unsupported camera animation format");
        }

        const auto& keys = data.at("keyframes");

        if (!keys.is_array()) {
            throw std::runtime_error("Invalid keyframe array");
        }

        CameraAnimation animation;

        float previous_time = -1.0f;

        for (const auto& key : keys) {
            const float time = key.at("time").get<float>();

            const auto& p = key.at("position");
            const auto& q = key.at("orientation");

            if (!p.is_array() || p.size() != 3 ||
                !q.is_array() || q.size() != 4) {
                throw std::runtime_error("Invalid camera pose");
            }

            CameraPose pose;

            pose.position = glm::vec3(
                    p.at(0).get<float>(),
                    p.at(1).get<float>(),
                    p.at(2).get<float>());

            pose.orientation = glm::quat(
                    q.at(0).get<float>(),
                    q.at(1).get<float>(),
                    q.at(2).get<float>(),
                    q.at(3).get<float>());

            pose.fov = key.at("fov").get<float>();

            const float norm2 =
                    glm::dot(pose.orientation, pose.orientation);

            if (!std::isfinite(time) ||
                time < 0.0f ||
                time <= previous_time ||
                !std::isfinite(pose.position.x) ||
                !std::isfinite(pose.position.y) ||
                !std::isfinite(pose.position.z) ||
                !std::isfinite(norm2) ||
                norm2 < 1e-12f ||
                !std::isfinite(pose.fov) ||
                pose.fov <= 0.0f ||
                pose.fov >= 180.0f) {
                throw std::runtime_error("Invalid camera keyframe");
            }

            pose.orientation =
                    glm::normalize(pose.orientation);

            animation.AddKeyframe(time, pose);

            previous_time = time;
        }

        return animation;
    }

} // namespace renderer