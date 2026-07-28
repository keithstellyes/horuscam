#include <iostream>

#include <SDL3/SDL_init.h>
#include <SDL3/SDL_camera.h>

int main()
{
    if(!SDL_Init(SDL_INIT_CAMERA)) {
        throw std::runtime_error("Failed to init camera!");
    }
    int count;
    SDL_CameraID *cameras = SDL_GetCameras(&count);
    std::cout << count << " cameras detected\n";

    for(int i = 0; i < count; i++) {
        int numberOfSpecs;
        SDL_CameraSpec **specs = SDL_GetCameraSupportedFormats(cameras[i], &numberOfSpecs);
        std::cout << numberOfSpecs << " specs\n";
        for(int j = 0; j < numberOfSpecs; j++) {
            SDL_CameraSpec *spec = specs[j];
            std::cout << "Pixel format: " << SDL_GetPixelFormatName(spec->format) << '\n';
            std::cout << spec->width << 'x' << spec->height << '\n';
            std::cout << (spec->framerate_numerator / spec->framerate_denominator) << " fps\n";
        }
        SDL_free(specs);
    }
    return 0;
}
