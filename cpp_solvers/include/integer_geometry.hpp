#pragma once

#include <cstddef>
#include <format>
#include <functional>

namespace aoc {

struct IPosition {
  using Int = long long int;

  IPosition() = default;
  IPosition(Int x, Int y);

  bool operator==(const IPosition &other) const;

  IPosition operator+(const IPosition &other) const;
  IPosition &operator+=(const IPosition &other);

  IPosition &operator-();

  IPosition operator-(const IPosition &other) const;
  IPosition &operator-=(const IPosition &other);

  IPosition operator*(Int scalar) const;
  IPosition &operator*=(Int scalar);

  IPosition operator/(Int scalar) const;
  IPosition &operator/=(Int scalar);

  friend std::size_t hash_value(const IPosition &pos);

  Int x{0};
  Int y{0};
};

} // namespace aoc

aoc::IPosition operator*(aoc::IPosition::Int scalar, const aoc::IPosition &pos);

namespace std {

template <> struct hash<aoc::IPosition> {
  std::size_t operator()(const aoc::IPosition &pos) const noexcept;
};

template <> struct formatter<aoc::IPosition> {
  constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

  auto format(const aoc::IPosition &pos, std::format_context &ctx) const {
    return std::format_to(ctx.out(), "({}, {})", pos.x, pos.y);
  }
};

} // namespace std
