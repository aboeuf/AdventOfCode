#include <geometry.hpp>

#include <cmath>

namespace aoc {

Position::Position(double x, double y) : x{x}, y{y} {}

Position Position::operator+(const Position &other) const {
  return Position{x + other.x, y + other.y};
}

Position &Position::operator+=(const Position &other) {
  x += other.x;
  y += other.y;
  return *this;
}

Position Position::operator-(const Position &other) const {
  return Position{x - other.x, y - other.y};
}

Position &Position::operator-=(const Position &other) {
  x -= other.x;
  y -= other.y;
  return *this;
}

Position Position::operator*(double scalar) const {
  return Position{scalar * x, scalar * y};
}

Position &Position::operator*=(double scalar) {
  x *= scalar;
  y *= scalar;
  return *this;
}

Position Position::operator/(double scalar) const {
  return Position{x / scalar, y / scalar};
}

Position &Position::operator/=(double scalar) {
  x /= scalar;
  y /= scalar;
  return *this;
}

Position operator*(double scalar, const Position &position) {
  return position * scalar;
}

Pose::Pose(double x, double y, double orientation)
    : position{x, y}, orientation{orientation} {}

Pose::Pose(const Position &position, double orientation)
    : position{position}, orientation{orientation} {}

Pose::Pose(Position &&position, double orientation)
    : position{position}, orientation{orientation} {}

Rectangle::Rectangle(const Pose &center, double length, double width)
    : center{center}, length{length}, width{width} {}

Rectangle::Rectangle(Pose &&center, double length, double width)
    : center{center}, length{length}, width{width} {}

Rectangle::Rectangle(const Position &min_corner, const Position &max_corner)
    : center{0.5 * (min_corner + max_corner), 0.},
      length{std::abs(max_corner.x - min_corner.x)},
      width{std::abs(max_corner.y - min_corner.y)} {}

} // namespace aoc
