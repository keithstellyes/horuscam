#pragma once

// SDL3 window + OpenGL 3.3 core context setup, shared by the sandbox
// milestones.

#include <GL/glew.h>
#include <SDL3/SDL.h>
#include <format>
#include <iostream>
#include <stdexcept>

namespace sdlgl {

struct Window {
    SDL_Window *window = nullptr;
    SDL_GLContext context = nullptr;

    Window(const char *title, int fallbackWidth, int fallbackHeight)
    {
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            throw std::runtime_error(
                std::format("SDL_Init(VIDEO) failed: {}", SDL_GetError()));
        }

        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                            SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

        int width = fallbackWidth;
        int height = fallbackHeight;
        SDL_Rect display;
        if (SDL_GetDisplayBounds(SDL_GetPrimaryDisplay(), &display)) {
            width = static_cast<int>(display.w * .75);
            height = static_cast<int>(display.h * .75);
        } else {
            std::cerr << "Warning: could not read display bounds, using "
                      << width << 'x' << height << '\n';
        }

        window = SDL_CreateWindow(title, width, height,
                                  SDL_WINDOW_RESIZABLE | SDL_WINDOW_OPENGL);
        if (window == nullptr) {
            throw std::runtime_error(
                std::format("SDL_CreateWindow failed: {}", SDL_GetError()));
        }

        context = SDL_GL_CreateContext(window);
        if (context == nullptr) {
            throw std::runtime_error(
                std::format("SDL_GL_CreateContext failed: {}", SDL_GetError()));
        }

        glewExperimental = GL_TRUE;
        GLenum glewStatus = glewInit();
        // On a Wayland session SDL gives us an EGL context, so GLEW's GLX
        // probe comes up empty. It still resolves the GL entry points, so
        // that particular error is not fatal.
#ifdef GLEW_ERROR_NO_GLX_DISPLAY
        if (glewStatus == GLEW_ERROR_NO_GLX_DISPLAY) {
            glewStatus = GLEW_OK;
        }
#endif
        if (glewStatus != GLEW_OK) {
            throw std::runtime_error(std::format(
                "glewInit failed: {}",
                reinterpret_cast<const char *>(glewGetErrorString(glewStatus))));
        }
        // GLEW's core-profile init leaves a harmless GL_INVALID_ENUM behind.
        glGetError();

        std::cout << std::format("OpenGL {} on {}\n",
                                 reinterpret_cast<const char *>(glGetString(GL_VERSION)),
                                 reinterpret_cast<const char *>(glGetString(GL_RENDERER)));
    }

    ~Window()
    {
        if (context != nullptr) {
            SDL_GL_DestroyContext(context);
        }
        if (window != nullptr) {
            SDL_DestroyWindow(window);
        }
        SDL_Quit();
    }

    Window(const Window &) = delete;
    Window &operator=(const Window &) = delete;

    void swap() const { SDL_GL_SwapWindow(window); }

    // Keeps the GL viewport matching the (resizable) window.
    void syncViewport() const
    {
        int w = 0;
        int h = 0;
        SDL_GetWindowSizeInPixels(window, &w, &h);
        glViewport(0, 0, w, h);
    }
};

// Returns false when the user asked to quit.
inline bool pumpEvents()
{
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            return false;
        }
        if (event.type == SDL_EVENT_KEY_DOWN &&
            (event.key.key == SDLK_ESCAPE || event.key.key == SDLK_Q)) {
            return false;
        }
    }
    return true;
}

} // namespace sdlgl
