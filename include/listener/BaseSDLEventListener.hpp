#ifndef BASE_SDL_EVENT_LISTENER_HPP
#define BASE_SDL_EVENT_LISTENER_HPP

#include <SDL2/SDL.h>
#include <memory>

class RuntimeContext;

class BaseSDLEventListener {
public:
    virtual ~BaseSDLEventListener() = default;

    void pollEvents(std::shared_ptr<RuntimeContext> ctx) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            handleEvent(event, ctx);
        }
    }

protected:
    virtual void handleEvent(const SDL_Event& event, std::shared_ptr<RuntimeContext> ctx) {
        switch (event.type) {
            case SDL_QUIT: onQuit(ctx); break;
            // --- Keyboard Events ---
            case SDL_KEYDOWN: onKeyDown(event.key, ctx); break;
            case SDL_KEYUP:   onKeyUp(event.key, ctx); break;
            // --- Mouse Events ---
            case SDL_MOUSEBUTTONDOWN: onButtonDown(event, ctx); break;
            case SDL_MOUSEBUTTONUP: onButtonUp(event, ctx); break;
            case SDL_MOUSEWHEEL: onMouseWheel(event, ctx); break;
            case SDL_MOUSEMOTION: onMouseMotion(event, ctx); break;
            case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_RESIZED) {
                    onWindowResized(event.window.data1, event.window.data2, ctx);
                }
                break;
        }
    }

    virtual void onQuit(std::shared_ptr<RuntimeContext> ctx) = 0;
    virtual void onWindowResized(uint32_t w, uint32_t h, std::shared_ptr<RuntimeContext> ctx) = 0;
    virtual void onMouseWheel(const SDL_Event& event, std::shared_ptr<RuntimeContext> ctx) = 0;
    virtual void onButtonDown(const SDL_Event& event, std::shared_ptr<RuntimeContext> ctx) = 0;
    virtual void onButtonUp(const SDL_Event& event, std::shared_ptr<RuntimeContext> ctx) = 0;
    virtual void onMouseMotion(const SDL_Event& event, std::shared_ptr<RuntimeContext> ctx) = 0;
    virtual void onKeyDown(const SDL_KeyboardEvent& event, std::shared_ptr<RuntimeContext> ctx) = 0;
    virtual void onKeyUp(const SDL_KeyboardEvent& event, std::shared_ptr<RuntimeContext> ctx) = 0;
};

#endif