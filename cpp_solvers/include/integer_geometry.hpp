#pragma once

#include <cstddef>
#include <format>
#include <functional>

namespace aoc::integer {


using Int = long long int;

struct Vector {
  Vector() = default;
  Vector(Int x, Int y);

  bool operator==(const Vector &other) const;

  Vector operator+(const Vector &other) const;
  Vector &operator+=(const Vector &other);

  Vector &operator-();

  Vector operator-(const Vector &other) const;
  Vector &operator-=(const Vector &other);

  Vector operator*(Int scalar) const;
  Vector &operator*=(Int scalar);

  Vector operator/(Int scalar) const;
  Vector &operator/=(Int scalar);

  friend std::size_t hash_value(const Vector &pos);

  Int x{0};
  Int y{0};
};

} // namespace aoc::integer

aoc::integer::Vector operator*(aoc::integer::Int scalar,
                               const aoc::integer::Vector &pos);

namespace std {

template <> struct hash<aoc::integer::Vector> {
  std::size_t operator()(const aoc::integer::Vector &pos) const noexcept;
};

template <> struct formatter<aoc::integer::Vector> {
  constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

  auto format(const aoc::integer::Vector &pos, std::format_context &ctx) const {
    return std::format_to(ctx.out(), "({}, {})", pos.x, pos.y);
  }
};

} // namespace std
