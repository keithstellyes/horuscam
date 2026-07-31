// Milestone 2: OpenCV pulls frames from the webcam, hands them to OpenGL as a
// texture, and they get rendered on an SDL window.
//
// Usage: cam-gl-sdl [camera index]

#include <opencv2/opencv.hpp>

#include "gl_util.hpp"
#include "sdl_gl.hpp"
#include "snapshot.hpp"

#include <format>
#include <iostream>
#include <stdexcept>

namespace {

const char *vertSrc = R"(#version 330 core
layout (location = 0) in vec3 pos;
layout (location = 1) in vec2 aTexCoord;
out vec2 texCoord;
void main()
{
    gl_Position = vec4(pos, 1.0);
    texCoord = aTexCoord;
}
)";

const char *fragSrc = R"(#version 330 core
in vec2 texCoord;
out vec4 FragColor;
uniform sampler2D tex;
void main()
{
    FragColor = vec4(texture(tex, texCoord).rgb, 1.0);
}
)";

cv::VideoCapture openCamera(int index)
{
    cv::VideoCapture capture(index, cv::CAP_V4L2);
    if (!capture.isOpened()) {
        throw std::runtime_error(
            std::format("Failed to open camera {}", index));
    }

    capture.set(cv::CAP_PROP_FRAME_WIDTH, 1280);
    capture.set(cv::CAP_PROP_FRAME_HEIGHT, 720);

    std::cout << std::format(
        "Camera {} opened at {}x{}\n", index,
        static_cast<int>(capture.get(cv::CAP_PROP_FRAME_WIDTH)),
        static_cast<int>(capture.get(cv::CAP_PROP_FRAME_HEIGHT)));

    return capture;
}

} // namespace

int main(int argc, char *argv[])
{
    if (argc > 2) {
        std::cerr << std::format("Usage: {} [camera index]\n", argv[0]);
        return 1;
    }

    try {
        int cameraIndex = argc > 1 ? std::stoi(argv[1]) : 0;
        cv::VideoCapture capture = openCamera(cameraIndex);

        sdlgl::Window window("sandbox: cam -> opengl -> sdl", 1280, 720);

        GLuint program = glutil::linkProgram(vertSrc, fragSrc);
        glUseProgram(program);
        glUniform1i(glGetUniformLocation(program, "tex"), 0);

        glutil::FullscreenQuad quad;
        quad.init();

        glutil::StreamTexture texture;
        texture.init(GL_RGB8);
        glActiveTexture(GL_TEXTURE0);

        cv::Mat frame;
        int frameIndex = 0;
        while (sdlgl::pumpEvents()) {
            if (!capture.read(frame) || frame.empty()) {
                std::cerr << "Dropped frame\n";
                continue;
            }
            // OpenCV hands back BGR; let the driver do the swizzle on upload.
            if (!frame.isContinuous()) {
                frame = frame.clone();
            }
            texture.upload(frame.cols, frame.rows, GL_BGR, frame.data);

            window.syncViewport();
            glClear(GL_COLOR_BUFFER_BIT);
            quad.draw();

            if (snapshot::maybeCapture(window.window, frameIndex++)) {
                break;
            }
            window.swap();
        }

        texture.destroy();
        quad.destroy();
        glDeleteProgram(program);
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
