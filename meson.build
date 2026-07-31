project(
  'snapchat-clone',
  'cpp',
  version: '0.1.0',
  default_options: [
    'cpp_std=c++23',
    'warning_level=3',
    'werror=false',
  ],
)

cpp = meson.get_compiler('cpp')

libsdl = dependency('sdl3', required: true)
libjpeg = dependency('libjpeg', required: true)
glew_dep = dependency('glew', required: true)

executable(
  'camls',
  'src/camls.cpp',
  dependencies: [libsdl]
)

executable(
  'mirror',
  'src/mirror.cpp',
  dependencies: [libsdl]
)

executable(
  'mirror-opengl',
  'src/mirror-opengl.cpp',
  dependencies: [libsdl, glew_dep, libjpeg]
)
