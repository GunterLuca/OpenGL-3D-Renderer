#include "Camera.hpp"

namespace gps {

    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp) {
        this->cameraPosition = cameraPosition;
        this->cameraTarget = cameraTarget;
        this->cameraUpDirection = glm::normalize(cameraUp);

        this->cameraFrontDirection = glm::normalize(this->cameraTarget - this->cameraPosition);
        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection, this->cameraUpDirection));
    }

    glm::mat4 Camera::getViewMatrix() {
        return glm::lookAt(this->cameraPosition, this->cameraTarget, this->cameraUpDirection);
    }

    void Camera::move(MOVE_DIRECTION direction, float speed) {
        if (direction == MOVE_FORWARD) {
            this->cameraPosition += this->cameraFrontDirection * speed;
        }
        if (direction == MOVE_BACKWARD) {
            this->cameraPosition -= this->cameraFrontDirection * speed;
        }
        if (direction == MOVE_LEFT) {
            this->cameraPosition -= this->cameraRightDirection * speed;
        }
        if (direction == MOVE_RIGHT) {
            this->cameraPosition += this->cameraRightDirection * speed;
        }

        // keep target in front of camera
        this->cameraTarget = this->cameraPosition + this->cameraFrontDirection;
    }

    void Camera::rotate(float pitch, float yaw) {
        // yaw/pitch accumulated exactly like your current code
        static float currentYaw = -90.0f;
        static float currentPitch = 0.0f;

        glm::vec3 worldUp(0.0f, 1.0f, 0.0f);

        currentYaw += yaw;
        currentPitch += pitch;

        if (currentPitch > 89.0f) currentPitch = 89.0f;
        if (currentPitch < -89.0f) currentPitch = -89.0f;

        glm::vec3 front;
        front.x = cos(glm::radians(currentYaw)) * cos(glm::radians(currentPitch));
        front.y = sin(glm::radians(currentPitch));
        front.z = sin(glm::radians(currentYaw)) * cos(glm::radians(currentPitch));

        this->cameraFrontDirection = glm::normalize(front);

        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection, worldUp));
        this->cameraUpDirection = glm::normalize(glm::cross(this->cameraRightDirection, this->cameraFrontDirection));

        this->cameraTarget = this->cameraPosition + this->cameraFrontDirection;
    }

    // ---- required by main.cpp ----
    glm::vec3 Camera::getCameraPosition() const {
        return this->cameraPosition;
    }

    void Camera::setPosition(const glm::vec3& pos) {
        this->cameraPosition = pos;
        this->cameraTarget = this->cameraPosition + this->cameraFrontDirection;
    }

} // namespace gps