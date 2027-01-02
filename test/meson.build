unit_tests = executable(
    'http_tests', 
    'http_test.cpp',
    'router_static_test.cpp',
    http_sources,
    include_directories : inc_dir,
    dependencies : gtest_dep
)

test('unit', unit_tests)


router_param_tests = executable(
    'router_param_tests',
    'router_param_test.cpp',
    http_sources,
    include_directories : inc_dir,
    dependencies : gtest_dep
)

test('router_params', router_param_tests)
