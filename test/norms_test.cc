/**
 * @file norms_tests.cc
 * @author Derek Huang
 * @brief Tests for norm functors
 * @copyright MIT License
 */

#include "pdmath/norms.h"

#include <climits>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <type_traits>

#include <Eigen/Core>
#include <gtest/gtest.h>

#include "pdmath/functional.h"
#include "pdmath/helpers.h"
#include "pdmath/type_traits.h"
#include "pdmath/types.h"
#include "pdmath/warnings.h"

namespace {

/**
 * Magnitude of largest value in `NORMS_TEST_VECTOR_VALUES`.
 */
#define NORMS_TEST_VALUES_ABS_MAX 8.1

/**
 * Values used in the `NormsTest` test fixture for populating `std::vector`.
 *
 * Used later in `MaxNormTest` test to test v1 norm object specializations. We
 * purposefully include zeroes to ensure that the 0-[psuedo]norm works too.
 */
#define NORMS_TEST_VECTOR_VALUES -5.7, 6, 0, -NORMS_TEST_VALUES_ABS_MAX, 0, 1.4

/**
 * Test input type for norm tests.
 *
 * @tparam T *Container*
 * @tparam P Order of the norm with `SIZE_MAX` for the max norm
 */
template <typename T, std::size_t P>
struct norm_test_input {};

/**
 * Templated test fixture for norm tests.
 *
 * @tparam T Input type
 */
template <typename T>
class NormsTest : public ::testing::Test {};

/**
 * Partial specialization for `norm_test_input<T, P>`.
 *
 * @tparam T *Container* type
 * @tparam P Desired norm order
 */
template <typename T, std::size_t P>
class NormsTest<norm_test_input<T, P>> : public ::testing::Test {
protected:
  using V = pdmath::range_value_t<T>;

  // input values + the maximum absolute value
  // note: use {{}} for interoperability with the Eigen::Matrix init list ctor
PDMATH_MSVC_WARNINGS_PUSH()
PDMATH_MSVC_WARNINGS_DISABLE(4305)
  static inline const T values_{{NORMS_TEST_VECTOR_VALUES}};
  static constexpr V values_abs_max_ = NORMS_TEST_VALUES_ABS_MAX;
PDMATH_MSVC_WARNINGS_POP()

  /**
   * Compute the expected and actual norms and compare.
   */
  void operator()() const
  {
    // norm object
    // note: cannot be constexpr even if we wanted to as p_norm is non-literal
    auto norm = []
    {
      // note: it's actually bad design to have the container type as part of
      // the norm type. would be better to use pdmath::span in the interface
      if constexpr (P == SIZE_MAX)
        return pdmath::max_norm<T>{};
      else
        return pdmath::p_norm<T>{P};
    }();
    // compute expected norm
    auto e_norm = []
    {
      // 0-[pseudo]norm
      if constexpr (P == 0) {
        V res{};
        pdmath::for_each(values_, [&res](auto& v) { res += (v != V{}); });
        return res;
      }
      // max norm
      // note: need cast for consistent type deduction
      else if constexpr (P == SIZE_MAX)
        return static_cast<V>(NORMS_TEST_VALUES_ABS_MAX);
      // p-norms
      else {
        auto sum = std::accumulate(
          values_.begin(),
          values_.end(),
          V{},
          // note: static_cast to ensure correct overload is selected
          [](V tgt, V x)
          {
            return tgt + std::pow(std::abs(x), static_cast<V>(P));
          }
        );
        return std::pow(sum, 1 / static_cast<V>(P));
      }
    }();
    // compare against actual computed by norm
    if constexpr (std::is_same_v<V, float>)
      EXPECT_FLOAT_EQ(e_norm, norm(values_));
    else
      EXPECT_DOUBLE_EQ(e_norm, norm(values_));
  }
};

using NormsTestTypes = ::testing::Types<
  norm_test_input<pdmath::vector_d, 0>,
  norm_test_input<Eigen::VectorXd, 1>,
  norm_test_input<pdmath::array_d<6>, 2>,
  norm_test_input<Eigen::VectorXf, 3>,
  norm_test_input<pdmath::vector_f, 4>,
  norm_test_input<pdmath::vector_d, 5>,
  norm_test_input<pdmath::vector_f, 6>,
  norm_test_input<pdmath::array_d<6>, 7>,
  norm_test_input<pdmath::array_f<6>, SIZE_MAX>,
  norm_test_input<pdmath::vector_f, SIZE_MAX>
>;
TYPED_TEST_SUITE(NormsTest, NormsTestTypes);

/**
 * Test that the norms work as intended.
 */
TYPED_TEST(NormsTest, Test)
{
  (*this)();
}

}  // namespace
