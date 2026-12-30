#pragma once

#include <converters.hpp>

#include <boost/container_hash/hash.hpp>

#include <format>
#include <functional>
#include <string_view>

namespace aoc::long_integer {

using UInt = unsigned long long int;

struct Int {
  UInt value{0};
  bool negative{false};

  Int() = default;

  Int(std::string str) {
    if (str.empty()) {
      return;
    }
    if (str[0] == '-') {
      str.erase(0, 1);
      negative = true;
    }
    value = aoc::toULongLongInt(str);
  }

  Int(UInt value) : value{value} {}

  Int(UInt value, bool negative) : value{value}, negative{negative} {}

  Int &operator+=(const Int &other) {
    if (negative == other.negative) {
      value += other.value;
    } else if (value > other.value) {
      value -= other.value;
    } else {
      value = other.value - value;
      negative = not negative;
    }
    if (value == 0) {
      negative = false;
    }
    return *this;
  }

  Int operator+(const Int &other) const {
    auto result = *this;
    result += other;
    return result;
  }

  Int &operator-() {
    negative = not negative;
    return *this;
  }

  Int &operator-=(const Int &other) {
    return *this += Int{other.value, not other.negative};
  }

  Int operator-(const Int &other) const {
    auto result = *this;
    result -= other;
    return result;
  }

  Int &operator*=(const Int &other) {
    value *= other.value;
    negative = negative != other.negative;
    if (value == 0) {
      negative = false;
    }
    return *this;
  }

  Int operator*(const Int &other) const {
    auto result = *this;
    result *= other;
    return result;
  }

  Int &operator/=(const Int &other) {
    value /= other.value;
    negative = negative != other.negative;
    return *this;
  }

  Int operator/(const Int &other) const {
    auto result = *this;
    result /= other;
    return result;
  }

  bool operator<(const Int &other) const {
    const auto lhs_negative = negative and value != 0;
    const auto rhs_negative = other.negative and other.value != 0;
    if (lhs_negative != rhs_negative) {
      return lhs_negative;
    }
    return lhs_negative ? value > other.value : value < other.value;
  }

  bool operator==(const Int &other) const = default;
};

inline std::size_t hash_value(const Int &integer) {
  auto seed = std::size_t{0};
  boost::hash_combine(seed, integer.value);
  boost::hash_combine(seed, integer.negative);
  return seed;
}

} // namespace aoc::long_integer

namespace std {

template <> struct formatter<aoc::long_integer::Int> : formatter<string_view> {
  auto format(const aoc::long_integer::Int &integer,
              format_context &ctx) const {
    const auto text =
        std::format("{}{}", integer.negative ? "-" : "", integer.value);
    return formatter<string_view>::format(text, ctx);
  }
};

template <> struct hash<aoc::long_integer::Int> {
  std::size_t operator()(const aoc::long_integer::Int &integer) const noexcept {
    return aoc::long_integer::hash_value(integer);
  }
};

} // namespace std
