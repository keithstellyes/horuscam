#include <iostream>
#include <SDL3/SDL.h>
#include <format>
#include <stdexcept>

#include "sdl3.hpp"

sdl::Camera pickCamera(int argc, const char *argv[])
{
    std::vector<SDL_CameraID> cameras = sdl::getCameras();
    if(cameras.size() == 0) {
        throw std::runtime_error("No cameras detected!");
    }
    for(size_t i = 0; i < cameras.size(); i++) {
        std::cout << std::format("Detected camera [{}] {} ({})\n", i, SDL_GetCameraName(cameras[i]), cameras[i]);
    }
    size_t cameraId = 0;
    if(argc > 1) {
        int parsed = std::stoi(argv[1]);
        if(parsed < 0) {
            throw std::runtime_error("Camera ID must be >= 0");
        }
        cameraId = static_cast<size_t>(parsed);
    }
    if(cameraId >= cameras.size()) {
        throw std::runtime_error(std::format("Given camera ID {}, but largest camera ID is {}", cameraId, cameras.size() - 1));
    }
    return sdl::Camera(cameras[cameraId]);
}

int main(int argc, const char *argv[])
{
    if(argc > 2) {
        std::cerr << "Usage: " << argv[0] << "[camera id, starting from 0]\n";
        return -1;
    }
    if(!SDL_Init(SDL_INIT_CAMERA)) {
        throw std::runtime_error("Failed to init camera!");
    }
    if(!SDL_Init(SDL_INIT_VIDEO)) {
        throw std::runtime_error("Failed to init video system!");
    }
    auto camera = pickCamera(argc, argv);
    std::cout << "Camera opened!\n";

    SDL_Window *window;
    SDL_Renderer *renderer;
    int width = 320;
    int height = 240;
    SDL_Rect displayDims;
    if (SDL_GetDisplayBounds(SDL_GetPrimaryDisplay(), &displayDims)) {
        width = static_cast<int>(displayDims.w * .75);
        height = static_cast<int>(displayDims.h * .75);
    } else {
        std::cerr << "Warning: failed to get dimensions of display to determine target window size\n";
    }
    if (!SDL_CreateWindowAndRenderer("mirror", width, height, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        return -2;
    }
    while(1) {
        SDL_Event event;
        SDL_PollEvent(&event);
        if(event.type == SDL_EVENT_QUIT) {
            break;
        }
        SDL_Surface *frame = SDL_AcquireCameraFrame(camera.camera, nullptr);
        if(frame != nullptr) {
            SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, frame);
            SDL_RenderClear(renderer);
            SDL_RenderTexture(renderer, tex, NULL, NULL);
            SDL_RenderPresent(renderer);
            SDL_ReleaseCameraFrame(camera.camera, frame);
        }
        // shooting for 120 fps, rounded up
        SDL_Delay(9);
    }
    return 0;
}
