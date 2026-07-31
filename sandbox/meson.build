project(
  'horuscam-sandbox',
  'cpp',
  version: '0.1.0',
  default_options: [
    'cpp_std=c++23',
    'warning_level=3',
    'werror=false',
  ],
)

libsdl = dependency('sdl3', required: true)
glew_dep = dependency('glew', required: true)
# Arch ships OpenCV 5 as opencv5.pc; fall back to opencv4 elsewhere.
opencv_dep = dependency('opencv5', 'opencv4', required: true)

# Milestone 1: Meson hello world
executable(
  'hello',
  'src/hello.cpp',
)

# Milestone 2: OpenCV frames -> OpenGL texture -> SDL window
executable(
  'cam-gl-sdl',
  'src/cam_gl_sdl.cpp',
  dependencies: [libsdl, glew_dep, opencv_dep],
)

# Milestone 3: person segmentation -> RGBA texture -> SDL window
executable(
  'person-rgba',
  'src/person_rgba.cpp',
  dependencies: [libsdl, glew_dep, opencv_dep],
)
