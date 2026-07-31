// Milestone 3: run person segmentation on each webcam frame, build an RGBA
// texture where only the person is opaque, and keep emitting it to the SDL
// window.
//
// The segmentation model is PPHumanSeg from the OpenCV Zoo. Fetch it with
// scripts/fetch-model.sh (it lands in models/ and is the default path).
//
// Usage: person-rgba [camera index] [model path]

#include <opencv2/dnn.hpp>
#include <opencv2/opencv.hpp>

#include "gl_util.hpp"
#include "sdl_gl.hpp"
#include "snapshot.hpp"

#include <filesystem>
#include <format>
#include <iostream>
#include <stdexcept>
#include <string>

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

// Composites the cut-out person over a checkerboard, so the alpha channel is
// actually visible rather than being blended against an opaque clear colour.
const char *fragSrc = R"(#version 330 core
in vec2 texCoord;
out vec4 FragColor;
uniform sampler2D tex;
uniform vec2 checkerScale;
void main()
{
    vec4 person = texture(tex, texCoord);

    vec2 cell = floor(texCoord * checkerScale);
    float odd = mod(cell.x + cell.y, 2.0);
    vec3 backdrop = mix(vec3(0.16), vec3(0.24), odd);

    FragColor = vec4(mix(backdrop, person.rgb, person.a), 1.0);
}
)";

constexpr int kModelInputSize = 192;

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

cv::dnn::Net loadModel(const std::string &path)
{
    if (!std::filesystem::exists(path)) {
        throw std::runtime_error(std::format(
            "Segmentation model not found at '{}'. Run scripts/fetch-model.sh "
            "to download it.",
            path));
    }

    // OpenCV 5's new graph engine mis-executes this model: it clamps a couple
    // of NaryEltwise shapes on load and the person probability then tops out
    // around 0.72 instead of reaching 1.0, so the mask comes back as a faint
    // smear over part of the person rather than a solid cut-out. The classic
    // engine runs it correctly, and readNet defaults to ENGINE_AUTO (new
    // first), so ask for the classic one explicitly.
#if CV_VERSION_MAJOR >= 5
    cv::dnn::Net net = cv::dnn::readNet(path, "", "", cv::dnn::ENGINE_CLASSIC);
#else
    cv::dnn::Net net = cv::dnn::readNet(path);
#endif
    if (net.empty()) {
        throw std::runtime_error(
            std::format("Failed to load segmentation model '{}'", path));
    }
    net.setPreferableBackend(cv::dnn::DNN_BACKEND_OPENCV);
    net.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);

    std::cout << std::format("Loaded segmentation model '{}'\n", path);
    return net;
}

// PPHumanSeg wants RGB, scaled to 0..1 then normalised to -1..1.
cv::Mat preprocess(const cv::Mat &frame)
{
    return cv::dnn::blobFromImage(frame, 1.0 / 127.5,
                                  cv::Size(kModelInputSize, kModelInputSize),
                                  cv::Scalar(127.5, 127.5, 127.5),
                                  /*swapRB=*/true, /*crop=*/false);
}

// Drops mask blobs too small to be a person, so a mislabelled doorframe or a
// bit of noise doesn't leave debris floating in the cut-out. Anything holding
// at least kMinBlobFraction of the mask survives, so a second person still
// makes it through.
void removeSpecks(cv::Mat &mask)
{
    constexpr double kMinBlobFraction = 0.01;

    cv::Mat binary;
    cv::threshold(mask, binary, 127, 255, cv::THRESH_BINARY);

    cv::Mat labels;
    cv::Mat stats;
    cv::Mat centroids;
    int count = cv::connectedComponentsWithStats(binary, labels, stats,
                                                 centroids, 8, CV_32S);

    const double minArea = kMinBlobFraction * mask.total();
    cv::Mat keep = cv::Mat::zeros(mask.size(), CV_8U);
    for (int label = 1; label < count; label++) { // 0 is the background
        if (stats.at<int>(label, cv::CC_STAT_AREA) >= minArea) {
            keep.setTo(255, labels == label);
        }
    }

    mask.setTo(0, keep == 0);
}

// The network emits a 1x2xHxW blob that has already been through a softmax
// (channel 0 background, channel 1 person, summing to 1). Channel 1 is the
// person probability directly - running another softmax over the two would
// squash the range into 0.27..0.73 and cost most of the model's confidence.
cv::Mat personMask(cv::Mat blob, cv::Size frameSize)
{
    if (blob.dims != 4 || blob.size[1] != 2) {
        throw std::runtime_error(std::format(
            "Unexpected segmentation output: dims={}, channels={}", blob.dims,
            blob.dims == 4 ? blob.size[1] : -1));
    }

    const cv::Mat probability(blob.size[2], blob.size[3], CV_32F,
                              blob.ptr<float>(0, 1));

    // Map probability to alpha with a gentle ramp across kEdgeLow..kEdgeHigh.
    // The output is strongly bimodal, so this mostly just keeps the upscaled
    // edge from turning into a wide gauzy halo; the genuinely uncertain band
    // still lands translucent, which is what softens the outline.
    constexpr double kEdgeLow = 0.35;
    constexpr double kEdgeHigh = 0.65;
    cv::Mat mask;
    probability.convertTo(mask, CV_8U, 255.0 / (kEdgeHigh - kEdgeLow),
                          -255.0 * kEdgeLow / (kEdgeHigh - kEdgeLow));

    removeSpecks(mask);

    // Upscaling from the model's 192x192 does most of the edge smoothing; the
    // blur just takes the staircase off it.
    cv::resize(mask, mask, frameSize, 0, 0, cv::INTER_LINEAR);
    cv::GaussianBlur(mask, mask, cv::Size(9, 9), 0);

    return mask;
}

} // namespace

int main(int argc, char *argv[])
{
    if (argc > 3) {
        std::cerr << std::format("Usage: {} [camera index] [model path]\n",
                                 argv[0]);
        return 1;
    }

    try {
        int cameraIndex = argc > 1 ? std::stoi(argv[1]) : 0;
        std::string modelPath =
            argc > 2 ? argv[2]
                     : "models/human_segmentation_pphumanseg_2023mar.onnx";

        cv::dnn::Net net = loadModel(modelPath);
        cv::VideoCapture capture = openCamera(cameraIndex);

        sdlgl::Window window("sandbox: person -> rgba -> sdl", 1280, 720);

        GLuint program = glutil::linkProgram(vertSrc, fragSrc);
        glUseProgram(program);
        glUniform1i(glGetUniformLocation(program, "tex"), 0);
        glUniform2f(glGetUniformLocation(program, "checkerScale"), 32.0f, 18.0f);

        glutil::FullscreenQuad quad;
        quad.init();

        glutil::StreamTexture texture;
        texture.init(GL_RGBA8);
        glActiveTexture(GL_TEXTURE0);

        cv::Mat frame;
        cv::Mat rgba;
        int frameIndex = 0;
        while (sdlgl::pumpEvents()) {
            if (!capture.read(frame) || frame.empty()) {
                std::cerr << "Dropped frame\n";
                continue;
            }

            net.setInput(preprocess(frame));
            cv::Mat mask = personMask(net.forward(), frame.size());

            // BGR frame + mask -> BGRA, uploaded as GL_BGRA so the driver
            // swizzles instead of us.
            cv::cvtColor(frame, rgba, cv::COLOR_BGR2BGRA);
            const int fromTo[] = {0, 3};
            cv::mixChannels(&mask, 1, &rgba, 1, fromTo, 1);
            if (!rgba.isContinuous()) {
                rgba = rgba.clone();
            }
            texture.upload(rgba.cols, rgba.rows, GL_BGRA, rgba.data);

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
