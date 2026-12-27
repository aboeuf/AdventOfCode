#pragma once

#include <cstddef>
#include <format>
#include <functional>
#include <utility>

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

inline Int manhattanDistance(const Vector &A, const Vector &B) {
  return std::abs(A.x - B.x) + std::abs(A.y - B.y);
}

enum class CardinalDirection { east, north, west, south };

inline CardinalDirection oppositeDirection(const CardinalDirection dir) {
  switch (dir) {
  case CardinalDirection::east:
    return CardinalDirection::west;
  case CardinalDirection::north:
    return CardinalDirection::south;
  case CardinalDirection::west:
    return CardinalDirection::east;
  case CardinalDirection::south:
    return CardinalDirection::north;
  }
  std::unreachable();
}

const auto cardinal_directions = std::unordered_map<CardinalDirection, Vector>{
    {CardinalDirection::east, Vector{1, 0}},
    {CardinalDirection::north, Vector{0, 1}},
    {CardinalDirection::west, Vector{-1, 0}},
    {CardinalDirection::south, Vector{0, -1}}};

const auto indexed_cardinal_directions = std::array<CardinalDirection, 4>{
    CardinalDirection::east, CardinalDirection::north, CardinalDirection::west,
    CardinalDirection::south};

inline std::optional<CardinalDirection> getCardinalDirection(const Vector &v) {
  if (v.x != 0 and v.y != 0) {
    return {};
  }
  if (v.x == 0) {
    return v.y < 0 ? CardinalDirection::south : CardinalDirection::north;
  }
  return v.x < 0 ? CardinalDirection::west : CardinalDirection::east;
}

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

namespace aoc::integer {

class AABB {
public:
  AABB() = default;
  AABB(Int xmin, Int xmax, Int ymin, Int ymax);

  const Int &xmin() const;
  const Int &xmax() const;
  const Int &ymin() const;
  const Int &ymax() const;

  Int width() const;
  Int height() const;

  Vector bottomLeft() const;
  Vector bottomRight() const;

  Vector topLeft() const;
  Vector topRight() const;

  bool operator==(const AABB &other) const;

  friend std::size_t hash_value(const AABB &box);

private:
  Int m_xmin;
  Int m_xmax;
  Int m_ymin;
  Int m_ymax;
};

} // namespace aoc::integer

namespace std {

template <> struct hash<aoc::integer::AABB> {
  std::size_t operator()(const aoc::integer::AABB &pos) const noexcept;
};

template <> struct formatter<aoc::integer::AABB> {
  constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

  auto format(const aoc::integer::AABB &box, std::format_context &ctx) const {
    return std::format_to(ctx.out(), "[({}, {}), ({}, {})]", box.xmin(),
                          box.xmax(), box.ymin(), box.ymax());
  }
};

} // namespace std
