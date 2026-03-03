#include <SDL2/SDL.h>
#include <SDL2/SDL_syswm.h>

// --- FIX FOR X11/OPENCV CONFLICT ---
#ifdef Status
#undef Status
#endif
// ------------------------------------

#include <iostream>
#include "App.hpp"
#include <context/RuntimeContext.hpp>
#include <listener/SDLEventListener.hpp>

int main(int argc, char** argv) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Filament Avatar App", 
        SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 
        1920, 1080, 
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );

    if (!window) {
        std::cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return 1;
    }

    // --- Get Native Window Handle for Filament ---
    SDL_SysWMinfo wmInfo;
    SDL_VERSION(&wmInfo.version);
    void* nativeWindow = nullptr;

    if (SDL_GetWindowWMInfo(window, &wmInfo)) {
        #if defined(SDL_VIDEO_DRIVER_X11)
            nativeWindow = (void*)(uintptr_t)wmInfo.info.x11.window;
        #elif defined(SDL_VIDEO_DRIVER_WINDOWS)
            nativeWindow = (void*)wmInfo.info.win.window;
        #endif
    }

    if (!nativeWindow) {
        std::cerr << "Could not get native window handle!" << std::endl;
        return 1;
    }

    std::shared_ptr<RuntimeContext> ctx = std::make_unique<RuntimeContext>();
    ctx->mRunning = false;
    std::shared_ptr<SDLEventListenerImpl> sdl_listener = std::make_unique<SDLEventListenerImpl>();
    
    try {
        App app;
        app.runtime_context = ctx;

        app.init(nativeWindow, 1920, 1080);
        app.postInitialization();
        

        ctx->mRunning = true;


        while (ctx->mRunning) {
            sdl_listener->pollEvents(ctx);

            app.render();
        }
        app.cleanup();
    } catch (const std::exception& e) {
        std::cerr << "Fatal Error: " << e.what() << std::endl;
    }

    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}