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

warning_flags = [
  '-Wall',
  '-Wextra',
  '-Wpedantic',
  '-Wconversion',
  '-Wsign-conversion',
  '-Wold-style-cast',
  '-Wnon-virtual-dtor',
  '-Woverloaded-virtual',
  '-Wnull-dereference',
  '-Wdouble-promotion',
  '-Wformat=2',
]

add_project_arguments(
  cpp.get_supported_arguments(warning_flags),
  language: 'cpp',
)

libsdl = dependency('sdl3', required: true)
dependency_json = dependency('nlohmann_json', required: true)

executable(
  'camls',
  'camls.cpp',
  dependencies: [libsdl]
)
