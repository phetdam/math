/**
 * @file pid_info_test.cc
 * @author Derek Huang
 * @brief pid_info.h unit tests
 * @copyright MIT License
 */

#include "pdmath/pid_info.h"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif  // WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <processthreadsapi.h>
#else
#include <sys/types.h>
#include <unistd.h>
#endif  // !defined(_WIN32)

#include <gtest/gtest.h>

#include "pdmath/testing/paths.h"

namespace {

/**
 * Test fixture for process information unit tests.
 */
class PidInfoTest : public ::testing::Test {};

/**
 * Test that `pid_path()` works as expected.
 */
TEST_F(PidInfoTest, SelfPathTest)
{
  EXPECT_EQ(pdmath::testing::test_runner_path(), pdmath::pid_path());
}

/**
 * Test that `pid_path()` using a PID works as expected.
 */
TEST_F(PidInfoTest, SelfPidPathTest)
{
#if defined(_WIN32)
  auto cur_pid = GetCurrentProcessId();
#else
  auto cur_pid = getpid();
#endif  // !defined(_WIN32)
  EXPECT_EQ(pdmath::testing::test_runner_path(), pdmath::pid_path(cur_pid));
}

}  // namespace
