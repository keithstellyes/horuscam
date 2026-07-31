# sandbox

Scratch project for working through [MILESTONES.md](MILESTONES.md) before the
pieces move into the main app. Standalone Meson project — the parent
`meson.build` does not pull it in.

## Dependencies

`sdl3`, `glew`, and OpenCV (`opencv5.pc`, falling back to `opencv4.pc`).
On Arch: `pacman -S sdl3 glew opencv`.

## Build

```sh
meson setup build
ninja -C build
```

## Milestones

### 1. Meson hello world

```sh
./build/hello
```

### 2. OpenCV → OpenGL → SDL

`cv::VideoCapture` pulls webcam frames, they get uploaded to an OpenGL texture
and drawn on a fullscreen quad in an SDL3 window.

```sh
./build/cam-gl-sdl [camera index]
```

### 3. Person segmentation → RGBA

Same pipeline, but each frame runs through
[PPHumanSeg](https://github.com/opencv/opencv_zoo/tree/main/models/human_segmentation_pphumanseg)
via `cv::dnn`. The person probability becomes the alpha channel of a BGRA
texture, which is composited over a checkerboard so the transparency is
visible.

```sh
./scripts/fetch-model.sh        # one-time, downloads ~6 MB into models/
./build/person-rgba [camera index] [model path]
```

## Controls

`Esc` or `q` closes the window.

## Snapshots

Both camera milestones honour `SANDBOX_SNAPSHOT`: set it to a path and the app
reads its framebuffer back after a few frames, writes a PNG, and exits. Handy
for checking output without a working desktop screenshot tool.

```sh
SANDBOX_SNAPSHOT=/tmp/shot.png SANDBOX_SNAPSHOT_FRAME=45 ./build/person-rgba
```
