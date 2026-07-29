#include <iostream>
#include "sdl3.hpp"

int main()
{
    if(!SDL_Init(SDL_INIT_CAMERA)) {
        throw std::runtime_error("Failed to init camera!");
    }
    std::vector<SDL_CameraID> cameras = sdl::getCameras();
    std::cout << cameras.size() << " cameras detected\n";

    for(SDL_CameraID camera : cameras) {
        std::vector<SDL_CameraSpec> specs = sdl::getCameraSupportedFormats(camera);
        std::cout << "=== Camera ===\n";
        std::cout << SDL_GetCameraName(camera) << '\n';
        std::cout << specs.size() << " specs\n";

        std::cout << "Pixel format,Dimensions,FPS\n";
        for(SDL_CameraSpec spec : specs) {
            std::cout << SDL_GetPixelFormatName(spec.format) << ',';
            std::cout << spec.width << 'x' << spec.height << ',';
            std::cout << (spec.framerate_numerator / spec.framerate_denominator) << "\n";
        }
    }
    return 0;
}
