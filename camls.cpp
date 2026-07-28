#include <iostream>

#include <SDL3/SDL_camera.h>

int main()
{
    int count;
    SDL_CameraID *cameras = SDL_GetCameras(&count);
    std::cout << count << " cameras detected\n";
    return 0;
}
