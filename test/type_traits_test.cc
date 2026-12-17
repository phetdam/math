/**
 * @file type_traits_test.cc
 * @author Derek Huang
 * @brief type_traits.h unit tests
 * @copyright MIT License
 */

#include "pdmath/type_traits.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <forward_list>
#include <deque>
#include <limits>
#include <list>
#include <memory>
#include <mutex>
#include <ostream>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <variant>
#include <vector>

#include <Eigen/Core>
#include <gtest/gtest.h>

#include "pdmath/common.h"
#include "pdmath/features.h"
#include "pdmath/fibonacci.h"
#include "pdmath/testing/utils.h"
#include "pdmath/types.h"
#include "pdmath/warnings.h"

namespace {

/**
 * Type traits test.
 *
 * This should be partially specialized as appropriate. Each specialization
 * should implement `void operator()() const` to run the actual test case.
 *
 * @tparam T Input type
 */
template <typename T>
class TypeTraitsTest : public ::testing::Test {};

/**
 * `pdmath::is_size_constructible` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_size_constructible_test {};

/**
 * Partial specialization for `pdmath::is_size_constructible` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_size_constructible_test<T, B>> : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_size_constructible_v<T>);
  }
};

/**
 * Simple user-defined type constructible via a `size_t`.
 */
class size_constructible_1 {
public:
  constexpr size_constructible_1(std::size_t) noexcept {}
};

/**
 * Simple user-defined type constructible via an `int`.
 *
 * This is used to test the fact that `is_constructible` uses
 * `T(std::declval<Ts>()...)` instead of `T{std::declval<Ts>()...}` as the
 * latter would not accept a narrowing conversion.
 */
class size_constructible_2 {
public:
  constexpr size_constructible_2(int) noexcept {}
};

// note: test types need to be defined via type alias as conditional
// compilation directives cannot be used in the middle of macros (UB)
using is_size_constructible_test_types = ::testing::Types<
  is_size_constructible_test<pdmath::vector_d, true>,
#if PDMATH_HAS_BOOST
  is_size_constructible_test<pdmath::boost_vector_f, true>,
#endif  // PDMATH_HAS_BOOST
#if PDMATH_HAS_EIGEN3
  is_size_constructible_test<Eigen::VectorXd, true>,
#endif  // PDMATH_HAS_EIGEN3
  is_size_constructible_test<std::list<double>, true>,
#if PDMATH_HAS_BOOST
  is_size_constructible_test<pdmath::boost_matrix_d, false>,
#endif  // PDMATH_HAS_BOOST
  is_size_constructible_test<pdmath::array_pair_d, false>,
  is_size_constructible_test<std::string, false>,
  is_size_constructible_test<std::mutex, false>,
  is_size_constructible_test<std::deque<double>, true>,
  is_size_constructible_test<size_constructible_1, true>,
  is_size_constructible_test<size_constructible_2, true>
>;

/**
 * `pdmath::has_operator_string` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct has_operator_string_test {};

/**
 * Partial specialization for `pdmath::has_operator_string` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<has_operator_string_test<T, B>> : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::has_operator_string_v<T>);
  }
};

/**
 * Template class castable to a `std::string` giving its mangled `typeid` name.
 *
 * @tparam T type
 */
template <typename T>
class printable {
public:
  operator std::string() const { return typeid(T).name(); }
};

/**
 * Class [implicitly] castable to a `std::string` containing `"hello"`.
 */
class implicit_hello {
public:
  operator std::string() const { return "hello"; }
};

/**
 * Class castable to a `std::string` containing `"hello"`, but only explicitly.
 */
class explicit_hello {
public:
  explicit operator std::string() const { return "hello"; }
};

/**
 * User-defined type that has no conversion to `std::string`.
 */
struct not_string_convertible {};

/**
 * `pdmath::is_ostreamable` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_ostreamable_test {};

/**
 * Partial specialization for `pdmath::is_ostreamable` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_ostreamable_test<T, B>> : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_ostreamable_v<T>);
  }
};

// note: test types need to be defined via type alias as conditional
// compilation directives cannot be used in the middle of macros (UB)
using has_operator_string_test_types = ::testing::Types<
  has_operator_string_test<printable<pdmath::array_pair_f>, true>,
  has_operator_string_test<implicit_hello, true>,
  has_operator_string_test<explicit_hello, true>,
#if PDMATH_HAS_BOOST
  has_operator_string_test<pdmath::boost_vector_d, false>,
#endif  // PDMATH_HAS_BOOST
  has_operator_string_test<std::list<int>, false>,
  has_operator_string_test<std::mutex, false>,
  has_operator_string_test<not_string_convertible, false>
>;

/**
 * User-defined type with `operator<<`.
 */
struct streamable {};

// silence MSVC C5245 (unreferenced function with internal linkage removed)
PDMATH_MSVC_WARNINGS_PUSH()
PDMATH_MSVC_WARNINGS_DISABLE(5245)
auto& operator<<(std::ostream& out, streamable value)
{
  return out << "<streamable at " << &value;
}
PDMATH_MSVC_WARNINGS_POP()

/**
 * User-defined type with no `operator<<`.
 */
struct not_streamable {};

/**
 * `pdmath::is_range` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_range_test {};

/**
 * Partial specialization for `pdmath::is_range` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_range_test<T, B>> : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_range_v<T>);
  }
};

/**
 * Vector wrapper class representing a range.
 *
 * @tparam T type
 */
template <typename T>
class vec_wrapper {
public:
  vec_wrapper(std::vector<T>&& values) noexcept : values_{std::move(values)} {}
  auto begin() const noexcept { return values_.begin(); }
  auto end() const noexcept { return values_.end(); }
  auto& operator[](std::size_t i) noexcept { return values_[i]; }
  auto& operator[](std::size_t i) const noexcept { return values_[i]; }
private:
  std::vector<T> values_;
};

/**
 * `pdmath::is_indirectly_readable` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_indirectly_readable_test {};

/**
 * Partial specialization for `pdmath::is_indirectly_readable` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_indirectly_readable_test<T, B>>
  : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_indirectly_readable_v<T>);
  }
};

/**
 * `pdmath::is_indirectly_writable` test input type.
 *
 * @tparam O Referenced type
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename O, typename T, bool B>
struct is_indirectly_writable_test {};

/**
 * Partial specialization for `pdmath::is_indirectly_writable` tests.
 *
 * @tparam O Referenced type
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename O, typename T, bool B>
class TypeTraitsTest<is_indirectly_writable_test<O, T, B>>
  : public ::testing::Test {
protected:
  void operator()() const
  {
    // note: extra parentheses to wrap traits as a single macro argument
    EXPECT_EQ(B, (pdmath::is_indirectly_writable_v<O, T>));
  }
};

/**
 * Type that is indirectly readable but *not* indirectly writable.
 *
 * It is not writable because it returns a prvalue that is not a proxy object.
 */
struct prvalue_readable {
  auto operator*() const noexcept
  {
    return 0.;
  }
};

/**
 * Type that is indirectly readable *and* indirectly writable.
 *
 * It satisfies both traits because it returns a proxy object by value.
 */
class prvalue_writable {
public:
  /**
   * Default ctor.
   */
  prvalue_writable() noexcept = default;

  /**
   * Proxy type for the `prvalue_writable`.
   */
  class proxy {
  private:
    /**
     * `operator=` constraint type alias.
     *
     * @tparam T type
     */
    template <typename T>
    using assign_constraint_t =
      pdmath::constraint_t<std::is_convertible_v<T, double>>;

  public:
    proxy(prvalue_writable& o) noexcept : o_{o} {}

    /**
     * Assignment operator accepting any convetible-to-double type.
     *
     * @note `operator=` does not take default arguments.
     *
     * @par
     *
     * @note For testing we purposefully allow lvalue proxy objects.
     *
     * @tparam T type
     */
    template <typename T, assign_constraint_t<T> = pdmath::constraint_v>
    void operator=(T&& v) const noexcept
    {
      o_.v_ = v;
    }

  private:
    prvalue_writable& o_;
  };

  /**
   * Return a proxy object to enable modification.
   */
  proxy operator*() noexcept
  {
    return *this;
  }

private:
  double v_{};
};

/**
 * `pdmath::is_weakly_incrementable` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_weakly_incrementable_test {};

/**
 * Partial specialization for `pdmath::is_weakly_incrementable` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_weakly_incrementable_test<T, B>>
  : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_weakly_incrementable_v<T>);
  }
};

/**
 * Type that is pre-incrementable.
 */
class pre_incrementable {
public:
  auto& operator++() noexcept { return *this; }
};

/**
 * Type that is post-incrementable.
 */
class post_incrementable {
public:
  auto operator++(int) noexcept { return *this; }
};

/**
 * Type that is both pre- and post- incrementable.
 */
class incrementable {
public:
  auto& operator++() noexcept { return *this; }
  auto operator++(int) noexcept { return *this; }
};

/**
 * `pdmath::is_movable` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_movable_test {};

/**
 * Partial specialization for `pdmath::is_movable` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_movable_test<T, B>> : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_movable_v<T>);
  }
};

/**
 * `pdmath::is_copyable` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_copyable_test {};

/**
 * Partial specialization for `pdmath::is_copyable` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_copyable_test<T, B>> : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_copyable_v<T>);
  }
};

/**
 * `pdmath::is_default_initializable` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_default_initializable_test {};

/**
 * Partial specialization for `pdmath::is_default_initializable` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_default_initializable_test<T, B>>
  : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_default_initializable_v<T>);
  }
};

/**
 * `pdmath::is_semiregular` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_semiregular_test {};

/**
 * Partial specialization for `pdmath::is_semiregular` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_semiregular_test<T, B>> : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_semiregular_v<T>);
  }
};

/**
 * `pdmath::is_iterator` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_iterator_test {};

/**
 * Partial specialization for `pdmath::is_iterator` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_iterator_test<T, B>> : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_iterator_v<T>);
  }
};

/**
 * C++20 iterator type that should be compared with a sentinel.
 *
 * This is a modified `SimpleIterator` from the cppreference page
 * https://en.cppreference.com/cpp/iterator/input_or_output_iterator and
 * satisfies the `std::input_iterator` C++20 concept.
 */
class simple_iterator {
public:
  using difference_type = std::ptrdiff_t;
  using value_type = int;

  /**
   * Sentinel type.
   *
   * This ensures iteration stops at `INT_MAX`.
   */
  struct sentinel {};

  /**
   * Default ctor.
   */
  constexpr simple_iterator() noexcept = default;

  /**
   * Return the current value.
   */
  constexpr int operator*() const noexcept
  {
    return value_;
  }

  /**
   * Pre-increment the current value.
   */
  constexpr auto& operator++() noexcept
  {
    value_++;
    return *this;
  }

  /**
   * Post-increment the current value.
   *
   * @note It is idiomatic to return the previous value of `*this` but we
   *  explicitly choose not to for testing purposes.
   */
  constexpr void operator++(int) noexcept
  {
    ++*this;
  }

  /**
   * Indicate when the iterator has reached `INT_MAX`.
   */
  constexpr bool operator==(sentinel) const noexcept
  {
    return value_ == (std::numeric_limits<decltype(value_)>::max)();
  }

private:
  int value_{};
};

/**
 * Indicate when the iterator has reached `INT_MAX.`
 *
 * This is required to ensure that `operator==` is symmetric.
 */
constexpr bool
operator==(simple_iterator::sentinel s, const simple_iterator& it) noexcept
{
  return it == s;
}

/**
 * `pdmath::is_legacy_iterator` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_legacy_iterator_test {};

/**
 * Partial specialization for `pdmath::is_legacy_iterator` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_legacy_iterator_test<T, B>> : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_legacy_iterator_v<T>);
  }
};

/**
 * Test input type template for type substitution tests.
 *
 * This supports common type substitution tests for template type aliases:
 *
 * 1. Checking that `S<T>` is equal to `U`
 * 2. Checking that `S<T>` is not equal to `U`
 * 3. Checking that `S<T>` type substitution fails
 *
 * For 2. use `pdmath::always_false<U>` instead of `U` directly and for 3. use
 * `pdmath::always_false<T>` instead of `T` directly and omit `U`.
 *
 * @tparam S Traits type or template type alias
 * @tparam T Input type
 * @tparam U Expected type
 */
template <template <typename...> typename S, typename T, typename U = void>
struct type_substitution_test {};

/**
 * Main partial specialization for type substitution tests.
 *
 * @tparam S Traits type or template type alias
 * @tparam T Input type
 * @tparam U Expected type
 */
template <template <typename...> typename S, typename T, typename U>
class TypeTraitsTest<type_substitution_test<S, T, U>> : public ::testing::Test {
protected:
  /**
   * Test function dispatcher template.
   *
   * For SFINAE to work we have to delay the instantiation and so cannot
   * directly use `S<T>` which could fail during the instantiation of the
   * `TypeTraitsTest<...>` itself and therefore cause a compile error.
   *
   * @tparam T_ Input type
   * @tparam U_ Expected type
   */
  template <typename T_, typename U_, typename = void>
  struct dispatcher {
    void operator()() const
    {
      GTEST_FAIL() << "S<T_> SFINAE failure";
    }
  };

  /**
   * Partial specialization for well-formed test that `S<T>` is `U`.
   *
   * @tparam T_ Input type
   * @tparam U_ Expected type
   */
  template <typename T_, typename U_>
  struct dispatcher<T_, U_, std::void_t<S<T_>> > {
    void operator()() const
    {
      EXPECT_TRUE((std::is_same_v<S<T_>, U_>));
    }
  };

  /**
   * Partial specialization for well-formed test that `S<T>` is *not* `U`.
   *
   * @tparam T_ Input type
   * @tparam U_ Expected type
   */
  template <typename T_, typename U_>
  struct dispatcher<T_, pdmath::always_false<U_>, std::void_t<S<T_>> > {
    void operator()() const
    {
      EXPECT_FALSE((std::is_same_v<S<T_>, U_>));
    }
  };

  /**
   * Evaluate the type substitution test.
   */
  void operator()() const
  {
    dispatcher<T, U>{}();
  }
};

/**
 * Partial specialization for type substitution failure tests.
 *
 * @tparam S Traits type or template type alias
 * @tparam T Input type
 */
template <template <typename...> typename S, typename T>
class TypeTraitsTest<type_substitution_test<S, pdmath::always_false<T>, void>>
  : public ::testing::Test {
protected:
  /**
   * Test function dispatcher template.
   *
   * The default template indicates that type substitution failed.
   *
   * @tparam T_ Input type
   */
  template <typename T_, typename = void>
  struct dispatcher {
    void operator()() const
    {
      GTEST_SUCCEED();
    }
  };

  /**
   * Partial specialization for well-formed `S<T>`.
   *
   * @tparam T_ Input type
   */
  template <typename T_>
  struct dispatcher<T_, std::void_t<S<T_>> > {
    void operator()() const
    {
      GTEST_FAIL() << "S<T_> SFINAE succeeded";
    }
  };

  /**
   * Evaluate the type substitution failure test.
   */
  void operator()() const
  {
    dispatcher<T>{}();
  }
};

/**
 * `pdmath::iter_reference` test input type.
 *
 * `T` and `U` should be specified as with for `type_substitution_test<T, U>`.
 *
 * @tparam T Input type
 * @tparam U Expected type
 */
template <typename T, typename U = void>
struct iter_reference_test {};

/**
 * Partial specialization for `pdmath::iter_reference` tests.
 *
 * @tparam T Input type
 * @tparam U Expected type
 */
template <typename T, typename U>
class TypeTraitsTest<iter_reference_test<T, U>> : public TypeTraitsTest<
  type_substitution_test<pdmath::iter_reference_t, T, U> > {};

/**
 * `pdmath::range_reference` test input type.
 *
 * `T` and `U` should be specified as with for `type_substitution_test<T, U>`.
 *
 * @tparam T Input type
 * @tparam U Expected type
 */
template <typename T, typename U = void>
struct range_reference_test {};

/**
 * Partial specialization for `pdmath::range_reference` tests.
 *
 * @tparam T Input type
 * @tparam U Expected type
 */
template <typename T, typename U>
class TypeTraitsTest<range_reference_test<T, U>> : public TypeTraitsTest<
  type_substitution_test<pdmath::range_reference_t, T, U> > {};

/**
 * `pdmath::iter_value` test input type.
 *
 * `T` and `U` should be specified as with for `type_substitution_test<T, U>`.
 *
 * @tparam T Input type
 * @tparam U Expected type
 */
template <typename T, typename U = void>
struct iter_value_test {};

/**
 * Partial specialization for `pdmath::iter_value` tests.
 *
 * @tparam T Input type
 * @tparam U Expected type
 */
template <typename T, typename U>
class TypeTraitsTest<iter_value_test<T, U>> : public TypeTraitsTest<
  type_substitution_test<pdmath::iter_value_t, T, U> > {};

/**
 * `pdmath::range_value` test input type.
 *
 * `T` and `U` should be specified as with for `type_substitution_test<T, U>`.
 *
 * @tparam T Input type
 * @tparam U Expected type
 */
template <typename T, typename U = void>
struct range_value_test {};

/**
 * Partial specialization for `pdmath::range_value` tests.
 *
 * @tparam T Input type
 * @tparam U Expected type
 */
template <typename T, typename U>
class TypeTraitsTest<range_value_test<T, U>> : public TypeTraitsTest<
  type_substitution_test<pdmath::range_value_t, T, U> > {};

/**
 * `pdmath::is_equality_comparable_with` test input type.
 *
 * @tparam T First type
 * @tparam U Second type
 * @tparam B Expected result
 */
template <typename T, typename U, bool B>
struct is_equality_comparable_with_test {};

/**
 * Partial specialization for `pdmath::is_equality_comparable_with` tests.
 *
 * @tparam T First type
 * @tparam U Second type
 * @tparam B Expected result
 */
template <typename T, typename U, bool B>
class TypeTraitsTest<is_equality_comparable_with_test<T, U, B>>
  : public ::testing::Test {
protected:
  void operator()() const
  {
    // note: extra parentheses to traits helper is a single macro argument
    EXPECT_EQ(B, (pdmath::is_equality_comparable_with_v<T, U>));
  }
};

/**
 * `pdmath::is_sentinel_for` test input type.
 *
 * @tparam S Sentinel type
 * @tparam I Iterator type
 * @tparam B Expected result
 */
template <typename S, typename I, bool B>
struct is_sentinel_for_test {};

/**
 * Partial specialization for `pdmath::is_sentinel_for` tests.
 *
 * @tparam S Sentinel type
 * @tparam I Iterator type
 * @tparam B Expected result
 */
template <typename S, typename I, bool B>
class TypeTraitsTest<is_sentinel_for_test<S, I, B>>
  : public ::testing::Test {
protected:
  void operator()() const
  {
    // note: extra parentheses to traits helper is a single macro argument
    EXPECT_EQ(B, (pdmath::is_sentinel_for_v<S, I>));
  }
};

/**
 * `pdmath::is_equality_comparable` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_equality_comparable_test {};

/**
 * Partial specialization for `pdmath::is_equality_comparable` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_equality_comparable_test<T, B>>
  : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_equality_comparable_v<T>);
  }
};

// note: reused by pdmath::is_inequality_comparable tests. Test should be a
// class template that takes the input type and expected boolean result
template <template <typename, bool> typename Test>
using is_equality_comparable_test_types_template = ::testing::Types<
  Test<std::vector<double>::iterator, true>,
  Test<int, true>,
  Test<const char*, true>,
  Test<const void*, true>,
  // LegacyIterator doesn't have to be equality comparable
  Test<pdmath::basic_fibonacci_generator, false>,
  // LegacyInputIterator requires equality comparable
  Test<pdmath::fibonacci_generator, true>,
  Test<std::mutex, false>
>;

/**
 * `pdmath::is_inequality_comparable` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_inequality_comparable_test {};

/**
 * Partial specialization for `pdmath::is_inequality_comparable` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_inequality_comparable_test<T, B>>
  : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_inequality_comparable_v<T>);
  }
};

/**
 * `pdmath::is_regular` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_regular_test {};

/**
 * Partial specialization for `pdmath::is_regular` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_regular_test<T, B>>
  : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_regular_v<T>);
  }
};

/**
 * `pdmath::is_incrementable` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_incrementable_test {};

/**
 * Partial specialization for `pdmath::is_incrementable` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_incrementable_test<T, B>>
  : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_incrementable_v<T>);
  }
};

/**
 * `pdmath::is_input_iterator` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_input_iterator_test {};

/**
 * Partial specialization for `pdmath::is_input_iterator` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_input_iterator_test<T, B>> : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_input_iterator_v<T>);
  }
};

/**
 * `pdmath::is_input_range` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_input_range_test {};

/**
 * Partial specialization for `pdmath::is_input_range` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_input_range_test<T, B>> : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_input_range_v<T>);
  }
};

// note: reused by some other range type traits tests. Test should be a class
// template that takes the input type and expected boolean result
template <template <typename, bool> typename Test>
using is_xrange_test_types_template = ::testing::Types<
  Test<std::vector<double>, true>,
  Test<std::forward_list<int>, true>,
  Test<std::list<int>, true>,
  Test<const char*, false>,
  // note: reference added to array internally
  Test<int[10], true>,
  // note: reference added to array internally is collapsed
  Test<int (&)[10], true>,
  Test<std::array<double, 16>, true>
>;

/**
 * `pdmath::is_legacy_input_iterator` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_legacy_input_iterator_test {};

/**
 * Partial specialization for `pdmath::is_legacy_input_iterator` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_legacy_input_iterator_test<T, B>>
  : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_legacy_input_iterator_v<T>);
  }
};

/**
 * `pdmath::is_forward_iterator` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_forward_iterator_test {};

/**
 * Partial specialization for `pdmath::is_forward_iterator` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_forward_iterator_test<T, B>>
  : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_forward_iterator_v<T>);
  }
};

/**
 * C++20 forward iterator type satisfying `std::forward_iterator`.
 *
 * This is a modified `SimpleForwardIterator` from the cppreference page
 * https://en.cppreference.com/cpp/iterator/forward_iterator.
 */
class simple_forward_iterator {
public:
  using difference_type = std::ptrdiff_t;
  using value_type = int;

  /**
   * Default ctor.
   */
  constexpr simple_forward_iterator() noexcept = default;

  /**
   * Return the current value.
   */
  constexpr int operator*() const noexcept
  {
    return value_;
  }

  /**
   * Pre-increment the current value.
   */
  constexpr auto& operator++() noexcept
  {
    value_++;
    return *this;
  }

  /**
   * Post-increment the current value.
   */
  constexpr auto operator++(int) noexcept
  {
    auto res = *this;
    ++*this;
    return res;
  }

  /**
   * Compare against another `simple_forward_iterator` for equality.
   */
  constexpr bool operator==(const simple_forward_iterator& it) const noexcept
  {
    return value_ == it.value_;
  }

private:
  int value_{};
};

/**
 * `pdmath::is_forward_range` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_forward_range_test {};

/**
 * Partial specialization for `pdmath::is_forward_range` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_forward_range_test<T, B>> : public ::testing::Test {
protected:
  void operator()() const
  {
    EXPECT_EQ(B, pdmath::is_forward_range_v<T>);
  }
};

/**
 * `pdmath::is_addition_supported_with` test input type.
 *
 * @tparam T First type
 * @tparam U Second type
 * @tparam B Expected result
 */
template <typename T, typename U, bool B>
struct is_addition_supported_with_test {};

/**
 * Partial specialization for `pdmath::is_addition_supported_with` tests.
 *
 * @tparam T First type
 * @tparam U Second type
 * @tparam B Expected result
 */
template <typename T, typename U, bool B>
class TypeTraitsTest<is_addition_supported_with_test<T, U, B>>
  : public ::testing::Test {
protected:
  void operator()() const
  {
    // note: extra parentheses to traits helper is a single macro argument
    EXPECT_EQ(B, (pdmath::is_addition_supported_with_v<T, U>));
  }
};

/**
 * `pdmath::is_subtraction_supported_with` test input type.
 *
 * @tparam T First type
 * @tparam U Second type
 * @tparam B Expected result
 */
template <typename T, typename U, bool B>
struct is_subtraction_supported_with_test {};

/**
 * Partial specialization for `pdmath::is_subtraction_supported_with` tests.
 *
 * @tparam T First type
 * @tparam U Second type
 * @tparam B Expected result
 */
template <typename T, typename U, bool B>
class TypeTraitsTest<is_subtraction_supported_with_test<T, U, B>>
  : public ::testing::Test {
protected:
  void operator()() const
  {
    // note: extra parentheses to traits helper is a single macro argument
    EXPECT_EQ(B, (pdmath::is_subtraction_supported_with_v<T, U>));
  }
};

/**
 * `pdmath::is_complete` test input type.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
struct is_complete_test {};

/**
 * Partial specialization for `pdmath::is_complete` tests.
 *
 * @tparam T Input type
 * @tparam B Expected result
 */
template <typename T, bool B>
class TypeTraitsTest<is_complete_test<T, B>> : public ::testing::Test {
protected:
  void operator()() const
  {
    // note: extra parentheses to traits helper is a single macro argument
    EXPECT_EQ(B, (pdmath::is_complete_v<T>));
  }
};

// incomplete type for is_complete tests
class incomplete_type;

// TODO: add more partial specializations and support code for TypeTraitsTest

// TypeTraitsTest input types
TYPED_TEST_SUITE(
  TypeTraitsTest,
  PDMATH_IDENTITY(
    pdmath::testing::merge_test_types_t<
      // pdmath::is_size_constructible
      is_size_constructible_test_types,
      // pdmath::has_operator_string
      has_operator_string_test_types,
      // pdmath::is_ostreamable
      ::testing::Types<
        is_ostreamable_test<std::string, true>,
        is_ostreamable_test<int, true>,
        is_ostreamable_test<void*, true>,
        is_ostreamable_test<streamable, true>,
        is_ostreamable_test<not_streamable, false>,
        is_ostreamable_test<double, true>
      >,
      // pdmath::is_range
      ::testing::Types<
        is_range_test<std::string, true>,
        is_range_test<int, false>,
        is_range_test<std::deque<int>, true>,
        is_range_test<std::vector<double>, true>,
        is_range_test<std::monostate, false>,
        is_range_test<std::list<unsigned>, true>,
        is_range_test<vec_wrapper<int>, true>
      >,
      // pdmath::is_indirectly_readable
      ::testing::Types<
        is_indirectly_readable_test<const char*, true>,
        is_indirectly_readable_test<const char&, false>,
        is_indirectly_readable_test<void*, false>,
        is_indirectly_readable_test<int, false>,
        is_indirectly_readable_test<std::unique_ptr<std::vector<double>>, true>,
        is_indirectly_readable_test<std::shared_ptr<std::string>, true>,
        is_indirectly_readable_test<std::string, false>,
        is_indirectly_readable_test<std::vector<int>::iterator, true>,
        is_indirectly_readable_test<std::string::iterator, true>,
        is_indirectly_readable_test<prvalue_readable, true>,
        is_indirectly_readable_test<prvalue_writable, true>
      >,
      // pdmath::is_indirectly_writable
      ::testing::Types<
        is_indirectly_writable_test<char*, char, true>,
        is_indirectly_writable_test<const char*, char, false>,
        is_indirectly_writable_test<double*, int, true>,
        is_indirectly_writable_test<std::vector<int>::iterator, unsigned, true>,
        is_indirectly_writable_test<std::vector<int>::const_iterator, int, false>,
        is_indirectly_writable_test<prvalue_readable, double, false>,
        is_indirectly_writable_test<prvalue_writable, int, true>
      >,
      // pdmath::is_weakly_incrementable
      ::testing::Types<
        is_weakly_incrementable_test<int, true>,
        is_weakly_incrementable_test<double, true>,
        is_weakly_incrementable_test<std::vector<int>::iterator, true>,
        is_weakly_incrementable_test<std::string::iterator, true>,
        is_weakly_incrementable_test<void, false>,
        is_weakly_incrementable_test<std::string, false>,
        is_weakly_incrementable_test<const char*, true>,
        // object type incomplete + does not admit operator++ or operator++(int)
        is_weakly_incrementable_test<const void*, false>,
        // not post-incrementable
        is_weakly_incrementable_test<pre_incrementable, false>,
        // not pre-incrementable
        is_weakly_incrementable_test<post_incrementable, false>,
        // pre- and post-incrementable
        is_weakly_incrementable_test<incrementable, true>
      >,
      // pdmath::is_movable
      ::testing::Types<
        is_movable_test<int, true>,
        is_movable_test<std::string, true>,
        // void is not movable
        is_movable_test<void, false>,
        // references are not directly movable (referred type is movable)
        is_movable_test<int&, false>,
        // function pointers are movable
        is_movable_test<void(*)(int), true>,
        // function type is not movable
        is_movable_test<int(double), false>
      >,
      // pdmath::is_copyable
      ::testing::Types<
        is_copyable_test<int, true>,
        is_copyable_test<void*, true>,
        is_copyable_test<std::string, true>,
        is_copyable_test<void(*)(), true>,
        is_copyable_test<std::unique_ptr<int>, false>,
        is_copyable_test<std::mutex, false>
      >,
      // pdmath::is_default_initializable
      ::testing::Types<
        is_default_initializable_test<int, true>,
        is_default_initializable_test<std::string, true>,
        is_default_initializable_test<std::monostate, true>,
        is_default_initializable_test<std::lock_guard<std::mutex>, false>
      >,
      // pdmath::is_semiregular
      ::testing::Types<
        is_semiregular_test<std::monostate, true>,
        is_semiregular_test<pdmath::type_identity<int>, true>,
        is_semiregular_test<std::string, true>,
        is_semiregular_test<std::mutex, false>,
        is_semiregular_test<std::unique_ptr<int>, false>,
        is_semiregular_test<std::lock_guard<std::mutex>, false>,
        is_semiregular_test<simple_iterator, true>
      >,
      // pdmath::is_iterator
      ::testing::Types<
        is_iterator_test<std::vector<int>::iterator, true>,
        is_iterator_test<std::string::iterator, true>,
        is_iterator_test<const char*, true>,
        is_iterator_test<int, false>,
        is_iterator_test<pdmath::fibonacci_generator, true>,
        is_iterator_test<simple_iterator, true>,
        is_iterator_test<simple_forward_iterator, true>
      >,
      // pdmath::is_legacy_iterator
      ::testing::Types<
        is_legacy_iterator_test<std::vector<int>::iterator, true>,
        is_legacy_iterator_test<std::string::iterator, true>,
        is_legacy_iterator_test<const char*, true>,
        // cannot dereference with incomplete type
        is_legacy_iterator_test<const void*, false>,
        is_legacy_iterator_test<pdmath::basic_fibonacci_generator, true>,
        is_legacy_iterator_test<pdmath::fibonacci_generator, true>
      >,
      // pdmath::iter_reference
      ::testing::Types<
        iter_reference_test<std::vector<int>::iterator, int&>,
        // note: const-qualified as the operator*() is const
        iter_reference_test<
          pdmath::basic_fibonacci_generator,
          const std::uint_fast64_t&
        >,
        // note: const-qualified as the operator*() is const
        iter_reference_test<
          pdmath::fibonacci_generator,
          const std::uint_fast64_t&
        >,
        iter_reference_test<std::vector<int>::const_iterator, const int&>,
        iter_reference_test<const double*, const double&>
      >,
      // pdmath::range_reference
      ::testing::Types<
        range_reference_test<std::vector<double>, double&>,
        range_reference_test<const double[10], const double&>,
        range_reference_test<std::array<unsigned, 10>, unsigned&>,
        range_reference_test<const std::array<int, 8>, const int&>,
        range_reference_test<const std::vector<int>, const int&>
      >,
      // pdmath::iter_value
      ::testing::Types<
        iter_value_test<std::vector<int>::iterator, int>,
        iter_value_test<const double*, double>,
        iter_value_test<
          pdmath::basic_fibonacci_generator,
          std::uint_fast64_t
        >,
        iter_value_test<
          pdmath::fibonacci_generator,
          std::uint_fast64_t
        >,
        // test against expected incorrect types too
        iter_value_test<const double*, pdmath::always_false<int>>,
        iter_value_test<
          std::deque<unsigned>::iterator,
          pdmath::always_false<double>
        >,
        // test against types that fail SFINAE
        iter_value_test<pdmath::always_false<int>>,
        iter_value_test<pdmath::always_false<const void*>>,
        iter_value_test<pdmath::always_false<std::monostate>>
      >,
      // pdmath::range_value
      ::testing::Types<
        range_value_test<std::vector<double>, double>,
        range_value_test<vec_wrapper<int>, int>,
        range_value_test<std::deque<unsigned>, unsigned>,
        range_value_test<std::string, char>,
        // test against expected incorrect types too
        range_value_test<std::vector<int>, pdmath::always_false<std::string>>,
        range_value_test<std::string, pdmath::always_false<int>>
      >,
      // pdmath::is_equality_comparable_with
      ::testing::Types<
        is_equality_comparable_with_test<int, double, true>,
        is_equality_comparable_with_test<int, std::string, false>,
        is_equality_comparable_with_test<std::mutex, int, false>,
        is_equality_comparable_with_test<std::string, const std::string&, true>,
        is_equality_comparable_with_test<float, double, true>,
        is_equality_comparable_with_test<void*, void*, true>,
        is_equality_comparable_with_test<char, std::variant<int, double>, false>,
        is_equality_comparable_with_test<char*, int, false>
      >,
      // pdmath::is_sentinel_for
      ::testing::Types<
        is_sentinel_for_test<const char*, const char*, true>,
        is_sentinel_for_test<
          std::vector<int>::iterator,
          std::vector<int>::iterator,
          true
        >,
        // int is not equality comparable with const char*
        is_sentinel_for_test<int, const char*, false>,
        // int is itself not an iterator type
        is_sentinel_for_test<int, int, false>,
        is_sentinel_for_test<simple_iterator::sentinel, simple_iterator, true>
      >,
      // pdmath::is_equality_comparable
      is_equality_comparable_test_types_template<is_equality_comparable_test>,
      // pdmath::is_inequality_comparable
      is_equality_comparable_test_types_template<is_inequality_comparable_test>,
      // pdmath::is_regular
      ::testing::Types<
        is_regular_test<int, true>,
        // note: operator== for std::monostate is defined out-of-line
        is_regular_test<std::monostate, true>,
        // note: type_identity<T> has no operator==
        is_regular_test<pdmath::type_identity<int>, false>,
        is_regular_test<std::unique_ptr<double[]>, false>,
        is_regular_test<simple_iterator, false>,
        is_regular_test<std::vector<int>::const_iterator, true>,
        is_regular_test<pdmath::fibonacci_generator, true>
      >,
      // pdmath::is_incrementable
      ::testing::Types<
        is_incrementable_test<int, true>,
        is_incrementable_test<const void*, false>,
        is_incrementable_test<const int*, true>,
        is_incrementable_test<std::forward_list<int>::iterator, true>,
        is_incrementable_test<std::vector<int>::const_iterator, true>,
        // note: operator++(int) returns void
        is_incrementable_test<simple_iterator, false>,
        // note: operator++(int) returns fibonacci_generator
        is_incrementable_test<pdmath::fibonacci_generator, true>
      >,
      // pdmath::is_input_iterator
      ::testing::Types<
        is_input_iterator_test<std::vector<int>::const_iterator, true>,
        is_input_iterator_test<std::string::const_iterator, true>,
        is_input_iterator_test<const char*, true>,
        is_input_iterator_test<pdmath::fibonacci_generator, true>,
        is_input_iterator_test<simple_iterator, true>,
        is_input_iterator_test<simple_forward_iterator, true>
      >,
      // pdmath::is_input_range
      is_xrange_test_types_template<is_input_range_test>,
      // pdmath::is_legacy_input_iterator
      ::testing::Types<
        is_legacy_input_iterator_test<std::vector<int>::iterator, true>,
        is_legacy_input_iterator_test<std::deque<unsigned>::iterator, true>,
        is_legacy_input_iterator_test<std::vector<int>::const_iterator, true>,
        // primitive types don't have members but qualify as input iterators
        is_legacy_input_iterator_test<const char*, false>,
        is_legacy_input_iterator_test<const void*, false>,
        is_legacy_input_iterator_test<int, false>,
        is_legacy_input_iterator_test<std::string::iterator, true>,
        is_legacy_input_iterator_test<std::string, false>,
        is_legacy_input_iterator_test<pdmath::basic_fibonacci_generator, false>,
        is_legacy_input_iterator_test<pdmath::fibonacci_generator, true>
      >,
      // pdmath::is_forward_iterator
      ::testing::Types<
        is_forward_iterator_test<std::forward_list<int>::iterator, true>,
        is_forward_iterator_test<std::vector<int>::const_iterator, true>,
        // note: simple_iterator is not equality-comparable with itself and
        // doesn't satisfy incrementable since its operator++(int) returns void
        is_forward_iterator_test<simple_iterator, false>,
        is_forward_iterator_test<simple_forward_iterator, true>,
        // note: fibonacci_generator satisfies *LegacyForwardIterator* named
        // requirements and so is equality-comparable with itself and has an
        // operator++(int) that returns fibonacci_generator
        is_forward_iterator_test<pdmath::fibonacci_generator, true>,
        is_forward_iterator_test<const double*, true>,
        is_forward_iterator_test<const void*, false>
      >,
      // pdmath::is_forward_range
      is_xrange_test_types_template<is_forward_range_test>,
      // pdmath::is_addition_supported_with
      ::testing::Types<
        is_addition_supported_with_test<int, double, true>,
        is_addition_supported_with_test<double, int, true>,
        is_addition_supported_with_test<std::string, std::string, true>,
        is_addition_supported_with_test<int, std::string, false>,
        is_addition_supported_with_test<void*, std::string, false>,
        is_addition_supported_with_test<void*, unsigned, false>,
        is_addition_supported_with_test<char, char, true>,
        is_addition_supported_with_test<double*, std::size_t, true>,
        is_addition_supported_with_test<std::size_t, double*, true>,
        is_addition_supported_with_test<
          std::vector<int>::iterator, unsigned, true
        >,
        is_addition_supported_with_test<
          int, std::vector<int>::const_iterator, true
        >,
        is_addition_supported_with_test<pdmath::fibonacci_generator, int, false>,
        is_addition_supported_with_test<std::set<unsigned>::iterator, int, false>
      >,
      // pdmath::is_subtraction_supported_with
      ::testing::Types<
        is_subtraction_supported_with_test<double, int, true>,
        is_subtraction_supported_with_test<unsigned, unsigned, true>,
        is_subtraction_supported_with_test<std::set<int>, double, false>,
        is_subtraction_supported_with_test<void*, int, false>,
        is_subtraction_supported_with_test<double*, std::size_t, true>,
        is_subtraction_supported_with_test<
          std::vector<int>::iterator, unsigned, true
        >,
        is_subtraction_supported_with_test<
          unsigned, std::vector<int>::iterator, false
        >
      >,
      // pdmath::is_complete
      ::testing::Types<
        is_complete_test<double, true>,
        is_complete_test<int, true>,
        is_complete_test<void, false>,
        // pointer to incomplete type is complete (as it is a pointer)
        is_complete_test<void*, true>,
        is_complete_test<incomplete_type, false>,
        is_complete_test<incomplete_type*, true>,
        is_complete_test<std::vector<int>, true>,
        // function pointers are complete types too
        is_complete_test<void (*)(int), true>,
        // note: even if the function pointer involves an incomplete type,
        // since it is a pointer type, it is still a complete type
        is_complete_test<incomplete_type (*)(void*), true>,
        // array types
        is_complete_test<int[], false>,
        is_complete_test<int[5], true>,
        is_complete_test<char[][4], false>,
        is_complete_test<char[4][4], true>,
        is_complete_test<double[], false>,
        // note: array of known bound of incomplete type is also incomplete
        is_complete_test<incomplete_type[4], false>,
        // note: template with incomplete type is complete
        is_complete_test<pdmath::testing::type_pack<void>, true>,
        is_complete_test<pdmath::testing::type_pack<incomplete_type>, true>
      >
    >
  )
);

/**
 * Evaluate the type traits test.
 */
TYPED_TEST(TypeTraitsTest, Test)
{
  (*this)();
}

}  // namespace
