#ifndef BASE_SDL_EVENT_LISTENER_IMPL_HPP
#define BASE_SDL_EVENT_LISTENER_IMPL_HPP

#include <listener/BaseSDLEventListener.hpp>
#include <SDL2/SDL.h>
#include <iostream>

class SDLEventListenerImpl : public BaseSDLEventListener {
public:
    void onWindowResized(uint32_t w, uint32_t h, std::shared_ptr<RuntimeContext> ctx) override {
        resize(w, h, ctx);
        std::cout << "Viewport adjusted to: " << w << "x" << h << std::endl;
    }

    void onQuit(std::shared_ptr<RuntimeContext> ctx) override {
        ctx->mRunning = false;
        std::cout << "Quit event received." << std::endl;
    }

    void onMouseWheel(const SDL_Event& event, std::shared_ptr<RuntimeContext> ctx) override {
        if (ctx->cameraController) {
            ctx->cameraController->handleZoom(event.wheel.y);
        }
    }

    void onButtonDown(const SDL_Event& event, std::shared_ptr<RuntimeContext> ctx) override {
        if (event.button.button == SDL_BUTTON_LEFT)  ctx->mLeftClick = true;
        if (event.button.button == SDL_BUTTON_RIGHT) ctx->mRightClick = true;
    }

    void onButtonUp(const SDL_Event& event, std::shared_ptr<RuntimeContext> ctx) override {
        if (event.button.button == SDL_BUTTON_LEFT)  ctx->mLeftClick = false;
        if (event.button.button == SDL_BUTTON_RIGHT) ctx->mRightClick = false;
    }

    void onMouseMotion(const SDL_Event& event, std::shared_ptr<RuntimeContext> ctx) override {
        // If either button is held, we rotate the camera
        if ((ctx->mLeftClick || ctx->mRightClick) && ctx->cameraController) {
            ctx->cameraController->handleRotation(event.motion.xrel, event.motion.yrel);
        }
    }

    void resize(uint32_t w, uint32_t h, std::shared_ptr<RuntimeContext> ctx) {
        if (ctx->cameraController) ctx->cameraController->handleResize(w, h);
    }

    void onKeyDown(const SDL_KeyboardEvent& event, std::shared_ptr<RuntimeContext> ctx) {
        switch (event.keysym.sym) {
            case SDLK_ESCAPE:
                ctx->mRunning = false;
                std::cout << "Quit event received." << std::endl;
                break;
                
            
        }
    }

    void onKeyUp(const SDL_KeyboardEvent& event, std::shared_ptr<RuntimeContext> ctx) {
        // Handle key releases here if needed (e.g., stopping movement)
    }

};

#endif