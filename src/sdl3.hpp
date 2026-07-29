#include <SDL3/SDL_init.h>
#include <SDL3/SDL_camera.h>

#include <vector>

namespace sdl {
    std::vector<SDL_CameraID> getCameras()
    {
        int count;
        SDL_CameraID *cameras = SDL_GetCameras(&count);
        std::vector<SDL_CameraID> camerasv;
        for(int i = 0; i < count; i++) {
            camerasv.push_back(cameras[i]);
        }
        SDL_free(cameras);

        return camerasv;
    }

    std::vector<SDL_CameraSpec> getCameraSupportedFormats(SDL_CameraID id)
    {
        int numberOfSpecs;
        SDL_CameraSpec **specs = SDL_GetCameraSupportedFormats(id, &numberOfSpecs);

        std::vector<SDL_CameraSpec> specsv;
        for(int i = 0; i < numberOfSpecs; i++) {
            specsv.push_back(*(specs[i]));
        }
        SDL_free(specs);
        return specsv;
    }

    class Camera {
        public:
            SDL_Camera *camera = nullptr;
            Camera(SDL_CameraID id)
            {
                camera = SDL_OpenCamera(id, nullptr);
                if(camera == nullptr) {
                    throw std::runtime_error(std::format("Failed to open camera! SDL error: {}", SDL_GetError()));
                }
            }
            ~Camera()
            {
                if(camera != nullptr) {
                    SDL_CloseCamera(camera);
                }
            }
    };
}
