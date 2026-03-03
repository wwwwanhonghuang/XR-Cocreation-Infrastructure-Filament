#include <components/FilaCameraController.hpp>

void FilaCameraController::handleRotation(int xrel, int yrel) {
    mYaw   += xrel * SENSITIVITY;
    mPitch -= yrel * SENSITIVITY;

    // Avoid gimbal lock at the poles
    const float limit = (M_PI / 2.0f) - 0.1f;
    mPitch = std::clamp(mPitch, -limit, limit);
    
    update();
}

void FilaCameraController::handleZoom(int delta) {
    mRadius -= delta * ZOOM_SPEED;
    mRadius = std::clamp(mRadius, 0.1f, 20.0f);
    
    update();
}

void FilaCameraController::handleResize(uint32_t width, uint32_t height) {
    mView->setViewport({0, 0, width, height});
    double aspect = (double)width / height;
    mCamera->setProjection(45.0, aspect, 0.1, 100.0);
}

void FilaCameraController::update() {
    // Trigonometry to find point on a sphere relative to target
    float x = mRadius * std::cos(mPitch) * std::cos(mYaw);
    float y = mRadius * std::sin(mPitch);
    float z = mRadius * std::cos(mPitch) * std::sin(mYaw);

    filament::math::float3 eye = mTarget + filament::math::float3{x, y, z};
    mCamera->lookAt(eye, mTarget, {0.0f, 1.0f, 0.0f});
}