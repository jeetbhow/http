unit_tests = executable(
    'http_tests', 
    'http_test.cpp',
    'router_test.cpp',
    http_sources,
    include_directories : inc_dir,
    dependencies : gtest_dep
)

test('unit', unit_tests)
