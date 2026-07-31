#include <iostream>
#include <GL/glew.h>
#include <SDL3/SDL.h>
#include <format>
#include <stdexcept>

#include "sdl3.hpp"

#include <jpeglib.h>
#include <vector>
#include <stdexcept>
#include <cstring>


    std::vector<unsigned char>
decodeJPEG(const unsigned char *jpegData,
        size_t jpegSize,
        int &width,
        int &height)
{
    jpeg_decompress_struct cinfo;
    jpeg_error_mgr jerr;

    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_decompress(&cinfo);

    jpeg_mem_src(
            &cinfo,
            jpegData,
            jpegSize
            );

    int rc = jpeg_read_header(&cinfo, TRUE);

    if (rc != 1) {
        jpeg_destroy_decompress(&cinfo);
        throw std::runtime_error("Invalid JPEG");
    }

    jpeg_start_decompress(&cinfo);

    width = cinfo.output_width;
    height = cinfo.output_height;

    int channels = cinfo.output_components;

    if (channels != 3) {
        jpeg_destroy_decompress(&cinfo);
        throw std::runtime_error("Expected RGB JPEG");
    }

    std::vector<unsigned char> pixels(
            width * height * 3
            );

    while (cinfo.output_scanline < cinfo.output_height)
    {
        unsigned char *row =
            pixels.data() +
            cinfo.output_scanline * width * 3;

        jpeg_read_scanlines(
                &cinfo,
                &row,
                1
                );
    }

    jpeg_finish_decompress(&cinfo);
    jpeg_destroy_decompress(&cinfo);

    return pixels;
}

sdl::Camera pickCamera(int argc, const char *argv[])
{
    std::vector<SDL_CameraID> cameras = sdl::getCameras();
    if(cameras.size() == 0) {
        throw std::runtime_error("No cameras detected!");
    }
    for(size_t i = 0; i < cameras.size(); i++) {
        std::cout << std::format("Detected camera [{}] {} ({})\n", i, SDL_GetCameraName(cameras[i]), cameras[i]);
    }
    int cameraId = 0;
    if(argc > 1) {
        cameraId = std::stoi(argv[1]);
        if(cameraId < 0) {
            throw std::runtime_error("Camera ID must be >= 0");
        }
    }
    if(cameraId >= cameras.size()) {
        throw std::runtime_error(std::format("Given camera ID {}, but largest camera ID is {}", cameraId, cameras.size() - 1));
    }
    return sdl::Camera(cameras[cameraId]);
}

GLuint compileShader(const char *src, GLenum shaderType)
{
    GLuint shader = glCreateShader(shaderType);
    glShaderSource(shader, 1, &src, NULL);

    glCompileShader(shader);
    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, NULL, infoLog);
        throw std::runtime_error(infoLog);
    }
    return shader;
}

const char fragSrc[] =
"#version 330 core\n"
"out vec4 FragColor;\n"
"uniform sampler2D tex;\n"
"bool doYFlip = true;\n"
"\n"
"in vec2 texCoord;\n"
"void main()\n"
"{\n"
"vec2 realTexCoord = texCoord;\n"
"if(doYFlip) { realTexCoord.y = 1.0 - realTexCoord.y; }\n"
"vec4 color = texture(tex, realTexCoord);\n"
"FragColor = vec4(1.0 - color.r, 1.0 - color.g, 1.0 - color.b, 1.0);"
"}\n";

const char vertSrc[] =
"#version 330 core\n"
"layout (location=0) in vec3 pos;\n"
"layout (location=1) in vec2 aTexCoord;\n"
"out vec2 texCoord;\n"
"\n"
"void main()\n"
"{\n"
"gl_Position = vec4(pos, 1.0);\n"
"texCoord = aTexCoord;\n"
"}\n";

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
    SDL_CameraSpec spec;

    if (!SDL_GetCameraFormat(camera.camera, &spec)) {
        throw std::runtime_error(SDL_GetError());
    }

    std::cout << "Camera opened!\n";

    SDL_Window *window;
    int width = 320;
    int height = 240;
    SDL_Rect displayDims;
    if (SDL_GetDisplayBounds(SDL_GetPrimaryDisplay(), &displayDims)) {
        width = static_cast<int>(displayDims.w * .75);
        height = static_cast<int>(displayDims.h * .75);
    } else {
        std::cerr << "Warning: failed to get dimensions of display to determine target window size\n";
    }
    if ((window = SDL_CreateWindow("mirror", width, height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_OPENGL)) == nullptr) {
        return -2;
    }
    SDL_GLContext glcontext = SDL_GL_CreateContext(window);
    if(glcontext == nullptr) {
        throw std::runtime_error(SDL_GetError());
    }
    glewInit();
    GLuint texId;

    // 1. Generate and bind the texture
    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);

    // 2. Set texture filtering and wrapping parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    bool texInit = false;
    GLenum mode = GL_RGB;
    auto fragShader = compileShader(fragSrc, GL_FRAGMENT_SHADER);
    auto vertShader = compileShader(vertSrc, GL_VERTEX_SHADER);
    GLuint shaderProgram = glCreateProgram();

    glAttachShader(shaderProgram, vertShader);
    glAttachShader(shaderProgram, fragShader);
    glLinkProgram(shaderProgram);
    GLint success;
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        char log[1024];
        glGetProgramInfoLog(shaderProgram, sizeof(log), nullptr, log);
        throw std::runtime_error(log);
    }
    glDeleteShader(vertShader);
    glDeleteShader(fragShader);

    glUseProgram(shaderProgram);
    std::cout << "Shader program successfully created!\n";
    float vertices[] =
    {
        // positions        // texcoords
        1,  1, 0.0f, 1.0f, 1.0f,
        1, -1, 0.0f, 1.0f, 0.0f,
        -1, -1, 0.0f, 0.0f, 0.0f,
        -1, 1, 0.0f, 0.0f, 1.0f
    };

    unsigned int indices[] =
    {
        0,1,3,
        1,2,3
    };
    GLuint VAO, VBO, EBO;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER,
            sizeof(vertices),
            vertices,
            GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
            sizeof(indices),
            indices,
            GL_DYNAMIC_DRAW);

    glVertexAttribPointer(
            0,
            3,
            GL_FLOAT,
            GL_FALSE,
            5 * sizeof(float),
            (void*)0);

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
            1,
            2,
            GL_FLOAT,
            GL_FALSE,
            5 * sizeof(float),
            (void*)(3 * sizeof(float)));

    glEnableVertexAttribArray(1);
    std::cout << "Begin render loop\n";
    while(1) {
        SDL_Event event;
        SDL_PollEvent(&event);
        if(event.type == SDL_EVENT_QUIT) {
            break;
        }
        SDL_Surface *frame = SDL_AcquireCameraFrame(camera.camera, nullptr);

        if(frame != nullptr) {
            std::cout << SDL_GetPixelFormatName(frame->format) << '\n';
            auto rgb = decodeJPEG(
                    static_cast<const unsigned char *>(frame->pixels),
                    frame->pitch,   // or SDL's MJPG byte-count field
                    frame->w,
                    frame->h
                    );

            glBindTexture(GL_TEXTURE_2D, texId);

            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            std::cout << frame->w << 'x' << frame->h << '\n';

            glTexImage2D(
                    GL_TEXTURE_2D,
                    0,
                    GL_RGB,
                    frame->w,
                    frame->h,
                    0,
                    GL_RGB,
                    GL_UNSIGNED_BYTE,
                    rgb.data()
                    );

            SDL_ReleaseCameraFrame(camera.camera, frame);
            if(!texInit) {
                texInit = true;
            }
            std::cout << "Attaching frame to OpenGL texture!\n";

            glDrawElements(
                    GL_TRIANGLES,
                    6,
                    GL_UNSIGNED_INT,
                    0);
            SDL_GL_SwapWindow(window);

            SDL_ReleaseCameraFrame(camera.camera, frame);
        }
        // shooting for 120 fps, rounded up
        SDL_Delay(9);
    }
    return 0;
}
