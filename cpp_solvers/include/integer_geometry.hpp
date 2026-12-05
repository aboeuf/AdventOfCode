#pragma once

#include <cstddef>
#include <functional>

namespace aoc {

struct IPosition {
  using Int = long long int;

  IPosition() = default;
  IPosition(Int x, Int y);

  bool operator==(const IPosition &other) const;

  IPosition operator+(const IPosition &other) const;
  IPosition &operator+=(const IPosition &other);

  IPosition operator-(const IPosition &other) const;
  IPosition &operator-=(const IPosition &other);

  IPosition operator*(Int scalar) const;
  IPosition &operator*=(Int scalar);

  IPosition operator/(Int scalar) const;
  IPosition &operator/=(Int scalar);

  IPosition north() const;
  void goNorth();

  IPosition south() const;
  void goSouth();

  IPosition east() const;
  void goEast();

  IPosition west() const;
  void goWest();

  friend std::size_t hash_value(const IPosition &pos);

  Int x{0};
  Int y{0};
};

} // namespace aoc

namespace std {

template <> struct hash<aoc::IPosition> {
  std::size_t operator()(const aoc::IPosition &pos) const noexcept;
};

} // namespace std
