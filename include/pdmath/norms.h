/**
 * @file norms.h
 * @author Derek Huang
 * @brief C++ header for norm functors
 * @copyright MIT License
 */

#ifndef PDMATH_NORMS_H_
#define PDMATH_NORMS_H_

#include <climits>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <typeinfo>              // for well-formed typeid() usage
#include <utility>
#include <variant>

#include "pdmath/demangle.h"
#include "pdmath/helpers.h"
#include "pdmath/type_traits.h"

namespace pdmath {

// legacy implementation
inline namespace v1 {

/**
 * Base template class for vector/matrix norms.
 *
 * @tparam C_t *Container* type, ex. vector or matrix type
 */
template <typename C_t>
class norm {
public:
  PDMATH_USING_CONTAINER_TYPES(C_t);
  virtual ~norm() = default;
  virtual element_type operator()(const C_t&) = 0;
};

}  // inline namespace v1

namespace v2 {

/**
 * Customization point object for the vector p-norm.
 *
 * This operates on ranges of arithmetic types and for the general p-norm will
 * return `double` unless the value type is already a floating type.
 *
 * @tparam P Order of the norm
 */
template <std::size_t P>
class lp_norm_cpo {
public:
  /**
   * Return the p-norm of the given range.
   *
   * @tparam R Input range
   */
  template <typename R>
  auto operator()(
    R&& vs,
    constraint_t<std::is_convertible_v<range_value_t<R>, double> > = {})
    const noexcept
  {
    using std::begin;
    using std::end;
    // note: it need only be a LegacyIterator and st can be a sentinel type
    auto it = begin(vs);
    auto st = end(vs);
    // range value type + return type
    using T = range_value_t<R>;
    using U = std::conditional_t<std::is_floating_point_v<T>, T, double>;
    // starting value
    U res{};
    // note: only operator== needs implementation
    while (!(it == st)) {
      // note: use static_cast<U> to ensure correct overloading
      if constexpr (P == 1)
        res += std::abs(static_cast<U>(*it));
      else
        res += std::pow(std::abs(static_cast<U>(*it)), static_cast<U>(P));
      ++it;
    }
    // l1 norm
    if constexpr (P == 1)
      return res;
    // l2 norm
    else if constexpr (P == 2)
      return std::sqrt(res);
    // lp norm
    else
      return std::pow(res, 1 / static_cast<U>(P));
  }
};

/**
 * Specialization for the 0-[pseudo]norm.
 *
 * The return type is `std::size_t` for the count of non-zero elements.
 */
template <>
class lp_norm_cpo<0> {
public:
  /**
   * Return the 0-[pseudo]norm of the given range.
   *
   * @tparam R Input range
   */
  template <typename R>
  constexpr auto operator()(
    R&& vs,
    constraint_t<std::is_arithmetic_v<range_value_t<R>> > = {}) const noexcept
  {
    using std::begin;
    using std::end;
    // note: it need only be a LegacyIterator and st can be a sentinel type
    auto it = begin(vs);
    auto st = end(vs);
    // count of nonzero elements
    std::size_t n = 0u;
    // note: only operator== needs implementation
    while (!(it == st)) {
      n += (*it != range_value_t<R>{});
      ++it;
    }
    return n;
  }
};

/**
 * Specialization handling runtime selection of the norm order.
 *
 * Low-order values of `p` are directly handled via `lp_norm_cpo<p>`.
 */
template <>
class lp_norm_cpo<SIZE_MAX> {
public:
  /**
   * Return the p-norm of the given range.
   *
   * @tparam R Input range
   *
   * @param vs Input range
   * @param p Order of the norm
   */
  template <typename R>
  auto operator()(
    R&& vs,
    std::size_t p,
    constraint_t<std::is_convertible_v<range_value_t<R>, double> > = {})
    const noexcept
  {
    using std::begin;
    using std::end;
    // range value type + return type
    using T = range_value_t<R>;
    using U = std::conditional_t<std::is_floating_point_v<T>, T, double>;
    // handle using hard-coded CPOs for common cases
    switch (p) {
    // note: need cast to ensure consistent deduced return types
    case 0:   return static_cast<U>(lp_norm_cpo<0>{}(std::forward<R>(vs)));
    case 1:   return lp_norm_cpo<1>{}(std::forward<R>(vs));
    case 2:   return lp_norm_cpo<2>{}(std::forward<R>(vs));
    case 3:   return lp_norm_cpo<3>{}(std::forward<R>(vs));
    case 4:   return lp_norm_cpo<4>{}(std::forward<R>(vs));
    default:  break;
    }
    // handle higher-order norms
    // note: it need only be a LegacyIterator and st can be a sentinel type
    auto it = begin(vs);
    auto st = end(vs);
    // starting value
    U res{};
    // note: only operator== needs implementation
    while (!(it == st)) {
      // note: use static_cast<U> to ensure correct overloading
      res += std::pow(std::abs(static_cast<U>(*it)), static_cast<U>(p));
      ++it;
    }
    return std::pow(res, 1 / static_cast<U>(p));
  }
};

/**
 * Customization point object for the 0-[pseudo]norm.
 */
inline constexpr lp_norm_cpo<0> l0_norm;

/**
 * Customization point object for the 1-norm.
 */
inline constexpr lp_norm_cpo<1> l1_norm;

/**
 * Customization point object for the 2-norm.
 */
inline constexpr lp_norm_cpo<2> l2_norm;

/**
 * Customization point object for the p-norm based on runtime selection of `p`.
 */
inline constexpr lp_norm_cpo<SIZE_MAX> lp_norm;

}  // namespace v2

// legacy implementation
inline namespace v1 {

/**
 * Template class for the vector p-norm.
 *
 * When default constructed, defaults to the 2-norm, or Euclidean norm.
 *
 * @tparam V_t *Container* type representing a vector, e.g. `Eigen::VectorXd`
 */
template <typename V_t>
class p_norm : public norm<V_t> {
public:
  PDMATH_USING_CONTAINER_TYPES(V_t);

  /**
   * Constructor.
   *
   * @param p Order of the norm
   */
  p_norm(unsigned p = 2) : p_{p} {}

  /**
   * Return the p-norm of the vector.
   *
   * @param vs Container object to compute norm for
   */
  element_type operator()(const V_t& vs) override
  {
    return v2::lp_norm(vs, p_);
  }

private:
  unsigned p_;
};

// TODO: implement using v2::max_norm when possible

/**
 * Template class implementation for the max (infinity) norm.
 *
 * @tparam V_t *Container* type representing a vector, e.g. `Eigen::VectorXd`
 */
template <typename V_t>
class max_norm : public norm<V_t> {
public:
  PDMATH_USING_CONTAINER_TYPES(V_t);

  /**
   * Return max norm of `x`.
   */
  element_type operator()(const V_t& x) override
  {
    return std::abs(*std::max_element(x.cbegin(), x.cend(), max_comp));
  }

private:
  /**
   * Comparison function used by `std::max_element` in `operator()`.
   *
   * @param a `const T&` first value
   * @param b `const T&` second value
   * @returns `true` if `std::abs(a) < std::abs(b)` else `false`
   */
  static bool max_comp(const element_type& a, const element_type& b)
  {
    return std::abs(a) < std::abs(b);
  }
};

}  // inline namespace v1

}  // namespace pdmath

#endif  // PDMATH_NORMS_H_
