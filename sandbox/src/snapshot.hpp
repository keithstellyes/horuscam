#pragma once

// Sandbox convenience: set SANDBOX_SNAPSHOT=/path/to.png to have a milestone
// read its framebuffer back after a few frames, write it out, and exit. Lets
// the milestones be checked without a working desktop screenshot tool, and
// gives a headless-ish smoke test.
//
// SANDBOX_SNAPSHOT_FRAME overrides how many frames to render first (default
// 60) — the camera needs a moment to settle on an exposure.

#include <GL/glew.h>
#include <SDL3/SDL.h>
#include <opencv2/opencv.hpp>

#include <cstdlib>
#include <iostream>

namespace snapshot {

// Returns true once it has written the file; the caller should stop looping.
inline bool maybeCapture(SDL_Window *window, int frameIndex)
{
    const char *path = std::getenv("SANDBOX_SNAPSHOT");
    if (path == nullptr) {
        return false;
    }

    int target = 60;
    if (const char *override = std::getenv("SANDBOX_SNAPSHOT_FRAME")) {
        target = std::atoi(override);
    }
    if (frameIndex < target) {
        return false;
    }

    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(window, &width, &height);

    cv::Mat pixels(height, width, CV_8UC3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, width, height, GL_BGR, GL_UNSIGNED_BYTE, pixels.data);

    // GL's origin is bottom-left, PNG's is top-left.
    cv::flip(pixels, pixels, 0);
    cv::imwrite(path, pixels);

    std::cout << "Wrote snapshot to " << path << '\n';
    return true;
}

} // namespace snapshot
