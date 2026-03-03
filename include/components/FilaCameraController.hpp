#ifndef FILA_CAMERA_CONTROLLER_HPP
#define FILA_CAMERA_CONTROLLER_HPP

#include <filament/Camera.h>
#include <filament/View.h>
#include <filament/Viewport.h>
#include <math/vec3.h>
#include <algorithm>
#include <cmath>

class FilaCameraController {
public:
    // Constructor allows setting initial state
    FilaCameraController(filament::Camera* camera, filament::View* view, 
                         filament::math::float3 target = {0.0f, 0.0f, 0.0f},
                         float radius = 3.0f, 
                         float pitch = 0.0f, 
                         float yaw = -M_PI / 2.0f)
        : mCamera(camera), mView(view), mTarget(target), 
          mRadius(radius), mPitch(pitch), mYaw(yaw) {
        
        update(); // Set initial position
    }

    void handleZoom(int delta);
    void handleRotation(int xrel, int yrel);
    void handleResize(uint32_t width, uint32_t height);
    
    // Updates the target (e.g., if the avatar moves)
    void setTarget(filament::math::float3 target) { mTarget = target; update(); }
    
    // State for the main loop
    bool isLeftClicked = false;
    bool isRightClicked = false;
    void update();
private:
    

    filament::Camera* mCamera;
    filament::View* mView;

    filament::math::float3 mTarget;
    float mRadius;
    float mPitch;
    float mYaw;

    static constexpr float SENSITIVITY = 0.005f;
    static constexpr float ZOOM_SPEED = 0.2f;
};

#endif