project(
    'Mojito Utils',
    'cpp',
    default_options: [
        'cpp_std=c++20',
        'buildtype=debugoptimized',
        'b_ndebug=if-release',
    ],
    version: '0.1',
    meson_version: '>=1.1'
)

incdir = [
    include_directories('includes'),
]

srcs = [
    'src/mjt_utils/log.cpp',
]

cpp_args = []
link_args = []
buildtype = get_option('buildtype')

if buildtype == 'debug'
    cpp_args += ['-DDEBUG_MODE', '-g3', '-O0']
elif buildtype == 'release'
    cpp_args += ['-DRELEASE_MODE', '-DNEBUG']
elif buildtype == 'debugoptimized'
    cpp_args += ['-DDEBUG_MODE']
endif

if get_option('profiler')
    cpp_args += ['-pg', '-fno-pie', '-fno-omit-frame-pointer']
    link_args += ['-pg', '-no-pie']
endif

mjt_lib = both_libraries(
    'mjt_utils',
    srcs,
    include_directories: incdir,
    cpp_args: cpp_args,
    link_args: link_args,
)

mjt_dep = declare_dependency(
    link_with: mjt_lib,
    include_directories: incdir,
)

meson.override_dependency('mjt_utils', mjt_dep)

tests = {
    'assert_true': ['assert_true_test', 'test/assert_test.cpp', [], false],
    'assert_false': ['assert_false_test', 'test/assert_test.cpp', ['false'], true],
    'result_ok': ['result_ok_test', 'test/result_test.cpp', ['5.f'], false],
    'log': ['log_test', 'test/log_test.cpp', [], false],
}

foreach name, exe : tests
    test(
        name,
        executable(
            exe[0],
            exe[1],
            dependencies: mjt_dep,
            cpp_args: cpp_args,
            link_args: link_args,
        ),
        args: exe[2],
        should_fail: exe[3],
    )

endforeach