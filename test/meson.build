unit_tests = executable(
    'http_tests', 
    'http_test.cpp',
    'router_static_test.cpp',
    http_sources,
    include_directories : inc_dir,
    dependencies : gtest_dep
)

test('unit', unit_tests)


router_dynamic_tests = executable(
    'router_dynamic_tests',
    'router_dynamic_test.cpp',
    http_sources,
    include_directories : inc_dir,
    dependencies : gtest_dep
)

test('router_dynamic', router_dynamic_tests)
