project('http', 'cpp',
  version : '0.1',
  default_options : ['warning_level=3',
                     'cpp_std=c++14'])

inc_dir = include_directories('include')

subdir('src')

exe = executable('http', 'main.cpp', http_sources,
  include_directories : inc_dir,
  install : true)

test('basic', exe)
