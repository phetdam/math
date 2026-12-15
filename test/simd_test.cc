/**
 * @file simd_test.cc
 * @author Derek Huang
 * @brief simd.h unit tests
 * @copyright MIT License
 */

#include "pdmath/simd.h"

#include <string>
#include <type_traits>

#include <gtest/gtest.h>

#include "pdmath/features.h"
#include "pdmath/warnings.h"

namespace {

/**
 * SIMD test class template.
 *
 * Specializations must implement `void operator()() const` to run a test.
 *
 * @tparam T type
 */
template <typename T>
class SimdTest : public ::testing::Test {};

/**
 * `pdmath::is_simd_type` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_simd_type_test {};

/**
 * Name generator for SIMD tests.
 *
 * @note Currently unused as CMake < 4.2 doesn't correctly parsed typed tests
 *  that have custom names provided by a name generator.
 */
class simd_name_generator {
  /**
   * Name generation function implementation CPO.
   *
   * We use a CPO since function templates cannot be partially specialized.
   *
   * @tparam type
   */
  template <typename U>
  struct name_generator {};

  /**
   * Partial specialization for `is_simd_type_test`.
   *
   * @tparam T Input type
   * @tparam B Expected value
   */
  template <typename T, bool B>
  struct name_generator<is_simd_type_test<T, B>> {
    /**
     * Returns either a SIMD type name or the ordinal case number.
     *
     * We follow the Google Test naming convention so no leading underscores.
     */
    std::string operator()(int i) const
    {
// GCC warns about attributes being ignored on template arguments. this is due
// to how GCC implements the intrinsic SIMD types
PDMATH_GNU_WARNINGS_PUSH()
PDMATH_GNU_WARNINGS_DISABLE("-Wignored-attributes")
#if PDMATH_HAS_SSE
      if constexpr (std::is_same_v<T, __m128>)
        return "m128";
      else if constexpr (std::is_same_v<T, __m128d>)
        return "m128d";
      else if constexpr (std::is_same_v<T, __m128i>)
        return "m128i";
      else
#endif  // PDMATH_HAS_SSE
#if PDMATH_HAS_AVX
      if constexpr (std::is_same_v<T, __m256>)
        return "m256";
      else if constexpr (std::is_same_v<T, __m256d>)
        return "m256d";
      else if constexpr (std::is_same_v<T, __m256i>)
        return "m256i";
      else
#endif  // PDMATH_HAS_AVX
#if PDMATH_HAS_AVX512F
      if constexpr (std::is_same_v<T, __m512>)
        return "m512";
      else if constexpr (std::is_same_v<T, __m512d>)
        return "m512d";
      else if constexpr (std::is_same_v<T, __m512i>)
        return "m512i";
      else
#endif  // PDMATH_AVX512F
PDMATH_GNU_WARNINGS_POP()
        return std::to_string(i);
    }
  };

public:
  /**
   * Return the `TYPED_TEST` test case name to use given the type and ordinal.
   *
   * @tparam T type
   *
   * @param i Ordinal value for the test case type
   */
  template <typename T>
  static auto GetName(int i)
  {
    return name_generator<T>{}(i);
  }
};

/**
 * Partial specialization for `pdmath::is_simd_type` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class SimdTest<is_simd_type_test<T, B>> : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_simd_type_v<T>);
  }
};

// GCC warns about attributes being ignored on template arguments
PDMATH_GNU_WARNINGS_PUSH()
PDMATH_GNU_WARNINGS_DISABLE("-Wignored-attributes")
// note: need separate ::testing::Types<> since it is undefined behavior to
// have preprocessor directives in the middle of a macro
using is_simd_type_test_types = ::testing::Types<
#if PDMATH_HAS_SSE
  is_simd_type_test<__m128, true>,
  is_simd_type_test<__m128d, true>,
  is_simd_type_test<__m128i, true>,
#endif  // PDMATH_HAS_SSE
#if PDMATH_HAS_AVX
  is_simd_type_test<__m256, true>,
  is_simd_type_test<__m256d, true>,
  is_simd_type_test<__m256i, true>,
#endif  // PDMATH_HAS_AVX
#if PDMATH_HAS_AVX512F
  is_simd_type_test<__m512, true>,
  is_simd_type_test<__m512d, true>,
  is_simd_type_test<__m512i, true>,
#endif  // PDMATH_HAS_AVX512F
  is_simd_type_test<int, false>,
  is_simd_type_test<const void*, false>
>;
PDMATH_GNU_WARNINGS_POP()

// note: use pdmath::testing::merge_test_types_t later when necessary
TYPED_TEST_SUITE(SimdTest, is_simd_type_test_types);

/**
 * Run the test case.
 */
TYPED_TEST(SimdTest, Test)
{
  (*this)();
}

}  // namespace
