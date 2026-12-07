#pragma once

#include <linear_system.hpp>

#include <boost/multiprecision/cpp_int.hpp>

#include <format>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace aoc {

template <typename Scalar>
LinearEquation<Scalar> &
LinearEquation<Scalar>::operator*=(const Scalar scalar) {
  for (auto &[_, coefficient] : terms) {
    coefficient *= scalar;
  }
  constant *= scalar;
  simplify();
  return *this;
}

template <typename Scalar>
LinearEquation<Scalar>
LinearEquation<Scalar>::operator*(const Scalar scalar) const {
  auto result = *this;
  result *= scalar;
  return result;
}

template <typename Scalar>
LinearEquation<Scalar> &
LinearEquation<Scalar>::operator+=(const LinearEquation<Scalar> &other) {
  for (const auto &[variable, coefficient] : other.terms) {
    auto [it, is_new] = terms.try_emplace(variable, coefficient);
    if (not is_new) {
      it->second += coefficient;
    }
  }
  constant += other.constant;
  simplify();
}

template <typename Scalar>
LinearEquation<Scalar>
LinearEquation<Scalar>::operator+(const LinearEquation<Scalar> &other) const {
  auto result = *this;
  result += other;
  return result;
}

template <typename Scalar>
LinearEquation<Scalar> &
LinearEquation<Scalar>::operator-=(const LinearEquation<Scalar> &other) {
  for (const auto &[variable, coefficient] : other.terms) {
    auto [it, is_new] = terms.try_emplace(variable, -coefficient);
    if (not is_new) {
      it->second -= coefficient;
    }
  }
  constant -= other.constant;
  simplify();
  return *this;
}

template <typename Scalar>
LinearEquation<Scalar>
LinearEquation<Scalar>::operator-(const LinearEquation<Scalar> &other) const {
  auto result = *this;
  result -= other;
  return result;
}

template <typename Scalar>
LinearEquation<Scalar> LinearEquation<Scalar>::operator-() const {
  auto result = LinearEquation{};
  for (const auto &[variable, coefficient] : terms) {
    result.terms[variable] = -coefficient;
  }
  result.constant = -constant;
  result.simplify();
  return result;
}

template <typename Scalar>
std::string LinearEquation<Scalar>::toString() const {
  auto res = std::string{};
  if (not terms.empty() and std::begin(terms)->second < Scalar{0}) {
    res += "-";
  }
  for (auto it = std::begin(terms); it != std::end(terms); ++it) {
    const auto abs_coeff = std::abs(it->second);
    if (abs_coeff != Scalar{1}) {
      res += std::format("{} * ", abs_coeff);
    }
    res += it->first;
    if (std::next(it) != std::end(terms)) {
      res += std::next(it)->second < Scalar{0} ? " - " : " + ";
    }
  }
  res += std::format(" = {}", constant);
  return res;
}

template <typename Scalar> void LinearEquation<Scalar>::simplify() {
  for (auto it = std::begin(terms); it != std::end(terms);) {
    if (it->second == Scalar{0}) {
      it = terms.erase(it);
    } else {
      ++it;
    }
  }
}

template <typename Scalar>
std::map<std::string, Scalar> LinearSystem<Scalar>::solve() const {
  using WorkingScalar =
      std::conditional_t<std::is_integral_v<Scalar>,
                         boost::multiprecision::cpp_rational, Scalar>;
  using Row = LinearEquation<WorkingScalar>;
  auto pivots = std::map<std::string, Row>{};

  for (const auto &equation : equations) {
    auto row = Row{.terms = {}, .constant = WorkingScalar{equation.constant}};
    for (const auto &[variable, coefficient] : equation.terms) {
      if (coefficient != Scalar{0}) {
        row.terms.emplace(variable, WorkingScalar{coefficient});
      }
    }

    // Eliminate leading variables until this row contributes a new pivot.
    while (not row.terms.empty()) {
      const auto first = row.terms.begin();
      const auto pivot = pivots.find(first->first);
      if (pivot == pivots.end()) {
        break;
      }
      row -= pivot->second * first->second;
    }
    if (row.terms.empty()) {
      if (row.constant != WorkingScalar{0}) {
        throw std::domain_error("inconsistent linear system");
      }
      continue;
    }

    const auto variable = row.terms.begin()->first;
    const auto divisor = row.terms.begin()->second;
    for (auto &[_, coefficient] : row.terms) {
      coefficient /= divisor;
    }
    row.constant /= divisor;
    pivots.try_emplace(variable, std::move(row));
  }

  // Reduce above each pivot so that only free variables remain on its row.
  for (auto pivot = pivots.rbegin(); pivot != pivots.rend(); ++pivot) {
    const auto &[variable, row] = *pivot;
    for (auto earlier = std::next(pivot); earlier != pivots.rend(); ++earlier) {
      auto &target = earlier->second;
      const auto term = target.terms.find(variable);
      if (term != target.terms.end()) {
        target -= row * term->second;
      }
    }
  }

  auto solution = std::map<std::string, Scalar>{};
  for (const auto &[variable, row] : pivots) {
    if (row.terms.size() != 1u) {
      continue;
    }
    if constexpr (std::is_integral_v<Scalar>) {
      const auto value = boost::multiprecision::numerator(row.constant);
      if (boost::multiprecision::denominator(row.constant) == 1 and
          value >= std::numeric_limits<Scalar>::lowest() and
          value <= std::numeric_limits<Scalar>::max()) {
        solution.emplace(variable, value.template convert_to<Scalar>());
      }
    } else {
      solution.emplace(variable, row.constant);
    }
  }
  return solution;
}

} // namespace aoc
