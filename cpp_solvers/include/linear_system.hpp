#pragma once

#include <deque>
#include <map>
#include <string>

namespace aoc {

template <typename Scalar> struct LinearEquation {
  std::map<std::string, Scalar> terms;
  Scalar constant;

  LinearEquation &operator*=(const Scalar scalar);
  LinearEquation operator*(const Scalar scalar) const;

  LinearEquation &operator+=(const LinearEquation<Scalar> &other);
  LinearEquation operator+(const LinearEquation<Scalar> &other) const;

  LinearEquation &operator-=(const LinearEquation<Scalar> &other);
  LinearEquation operator-(const LinearEquation<Scalar> &other) const;

  LinearEquation operator-() const;

  std::string toString() const;

  void simplify();
};

} // namespace aoc

template <typename Scalar>
aoc::LinearEquation<Scalar>
operator*(const Scalar scalar, const aoc::LinearEquation<Scalar> &equation) {
  return equation * scalar;
}

namespace aoc {

template <typename Scalar> struct LinearSystem {
  std::deque<LinearEquation<Scalar>> equations;

  // Return the uniquely determined values representable as Scalar.
  std::map<std::string, Scalar> solve() const;
};

} // namespace aoc

#include <details/linear_system.ipp>
