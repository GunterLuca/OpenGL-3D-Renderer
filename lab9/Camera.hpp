#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace gps {

    enum MOVE_DIRECTION {
        MOVE_FORWARD,
        MOVE_BACKWARD,
        MOVE_RIGHT,
        MOVE_LEFT
    };

    class Camera {
    public:
        Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp);

        glm::mat4 getViewMatrix();

        void move(MOVE_DIRECTION direction, float speed);
        void rotate(float pitch, float yaw);

        // --- needed by your main.cpp (rain + collisions) ---
        glm::vec3 getCameraPosition() const;
        void setPosition(const glm::vec3& pos);

    private:
        glm::vec3 cameraPosition;
        glm::vec3 cameraTarget;

        glm::vec3 cameraFrontDirection;
        glm::vec3 cameraRightDirection;
        glm::vec3 cameraUpDirection;
    };

} // namespace gps