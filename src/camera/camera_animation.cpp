#include "camera/camera_animation.h"

namespace renderer {

    void CameraAnimation::AddKeyframe(
            float time,
            const CameraPose& pose)
    {
        position_track_.AddKeyframe(
                time, pose.position);

        orientation_track_.AddKeyframe(
                time, glm::normalize(pose.orientation));

        fov_track_.AddKeyframe(
                time, pose.fov);
    }

    CameraPose CameraAnimation::Evaluate(float time) const
    {
        CameraPose pose;

        pose.position = position_track_.Evaluate(time);
        pose.orientation = orientation_track_.Evaluate(time);
        pose.fov = fov_track_.Evaluate(time);

        return pose;
    }

    void CameraAnimation::Clear()
    {
        position_track_.Clear();
        orientation_track_.Clear();
        fov_track_.Clear();
    }

    float CameraAnimation::Duration() const
    {
        return position_track_.Duration();
    }

    bool CameraAnimation::Empty() const
    {
        return position_track_.Empty();
    }

    std::size_t CameraAnimation::KeyframeCount() const
    {
        return position_track_.keyframes().size();
    }

} // namespace renderer