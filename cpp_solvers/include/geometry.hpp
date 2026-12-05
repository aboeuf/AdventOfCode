#pragma once

#include <vector>

namespace aoc {

struct Position {
  Position() = default;
  Position(double x, double y);

  bool operator==(const Position &other) const;

  Position operator+(const Position &other) const;
  Position &operator+=(const Position &other);

  Position operator-(const Position &other) const;
  Position &operator-=(const Position &other);

  Position operator*(double scalar) const;
  Position &operator*=(double scalar);

  Position operator/(double scalar) const;
  Position &operator/=(double scalar);

  double x{};
  double y{};
};

Position operator*(double scalar, const Position &position);

struct Pose {
  Pose() = default;
  Pose(double x, double y, double orientation);
  Pose(const Position &position, double orientation);
  Pose(Position &&position, double orientation);

  Position position;
  double orientation{};
};

struct Rectangle {
  Rectangle() = default;
  Rectangle(const Pose &center, double length, double width);
  Rectangle(Pose &&center, double length, double width);

  Rectangle(const Position &min_corner, const Position &max_corner);

  Pose center;
  double length{};
  double width{};
};

struct Polygon {
  std::vector<Position> points;
};

} // namespace aoc
