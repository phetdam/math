cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION})

# all the test executables should link against gtest_main
link_libraries(GTest::Main)

# pdmath_test: general unit test runner
add_executable(
    pdmath_test
        akima_spline_test.cc
        fibonacci_test.cc
        golden_search_test.cc
        helpers_test.cc
        line_search_test.cc
        math_functions_test.cc
        math_functors_test.cc
        memory_test.cc
        natural_spline_test.cc
        norms_test.cc
        pid_info_test.cc
        program_banner_test.cc
        simd_test.cc
        span_test.cc
        tridiagonal_test.cc
        type_traits_test.cc
)
# TODO: need build-time CPU feature detection so we can determine what the
# highest /arch option we can use with pdmath_test is
if(NOT MSVC)
    # note: due to this we need to exclude simd_test.cc from unity builds
    set_source_files_properties(
        simd_test.cc PROPERTIES
        COMPILE_OPTIONS "-march=native"
    )
endif()
target_link_libraries(pdmath_test PRIVATE pdmath::Boost pdmath::Eigen3 pdmath)
# need /bigobj with MSVC for math_functors_test.cc
# TODO: may want to investigate why this is the case
if(MSVC)
    target_compile_options(pdmath_test PRIVATE /bigobj)
endif()

# test paths header (root-relative)
set(PDMATH_TESTING_PATHS_HEADER "include/pdmath/testing/paths.h")
# test paths header output (root-relative)
set(PDMATH_TESTING_PATHS_HEADER_OUT "${PDMATH_TESTING_PATHS_HEADER}")
if(PDMATH_IS_MULTI_CONFIG)
    string(PREPEND PDMATH_TESTING_PATHS_HEADER_OUT "$<CONFIG>/")
endif()
# pdmath_test output path generator expression
#
# note:
#
# we cannot use $<TARGET_FILE:pdmath_test> since TARGET_FILE is one of the
# target-based generator expressions that if used in the COMMAND for
# add_custom_command() will automatically add a target-level dependency, which
# in our case, would lead to a cyclic dependency graph (and CMake will error)
#
set(
    pdmath_test_output_genex
    "$<TARGET_FILE_DIR:pdmath_test>/$<TARGET_FILE_NAME:pdmath_test>"
)
# custom build rule to generate pdmath/testing/paths.h
add_custom_command(
    OUTPUT ${PROJECT_BINARY_DIR}/${PDMATH_TESTING_PATHS_HEADER_OUT}
    COMMAND ${CMAKE_COMMAND}
            -DPDMATH_TEST_RUNNER_PATH=${pdmath_test_output_genex}
            -P ${PROJECT_SOURCE_DIR}/cmake/pdmath_configure_file.cmake
            -- ${PROJECT_SOURCE_DIR}/${PDMATH_TESTING_PATHS_HEADER}.in
               ${PROJECT_BINARY_DIR}/${PDMATH_TESTING_PATHS_HEADER_OUT}
               @ONLY NEWLINE_STYLE LF
    DEPENDS ${PROJECT_SOURCE_DIR}/${PDMATH_TESTING_PATHS_HEADER}.in
    COMMENT "Generating ${PDMATH_TESTING_PATHS_HEADER_OUT}"
    VERBATIM
)
# add custom target for pdmath/testing/paths.h + add pdmath_test dependency
add_custom_target(
    pdmath_testing_paths_h
    DEPENDS ${PROJECT_BINARY_DIR}/${PDMATH_TESTING_PATHS_HEADER_OUT}
    VERBATIM
)
add_dependencies(pdmath_test pdmath_testing_paths_h)

include(GoogleTest)
# the official guidance is to use gtest_discover_tests, but do note that this
# results in ctest rerunning the test runner for each test case. this allows
# each test to be registered to ctest instead of treating the test runner as
# a single big test, but when run sequentially, results in a big slowdown. the
# test running script will by default use half the available threads to invoke
# the repeated test runner calls in parallel in an effort to speed things up.
gtest_discover_tests(pdmath_test)
# add_test(pdmath_test pdmath_test --gtest_color=yes)
