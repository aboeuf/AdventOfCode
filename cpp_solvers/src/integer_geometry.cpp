#include <integer_geometry.hpp>

#include <boost/container_hash/hash.hpp>

namespace aoc {

IPosition::IPosition(IPosition::Int x, IPosition::Int y) : x{x}, y{y} {}

bool IPosition::operator==(const IPosition &other) const {
  return x == other.x and y == other.y;
}

IPosition IPosition::operator+(const IPosition &other) const {
  return IPosition{x + other.x, y + other.y};
}

IPosition &IPosition::operator+=(const IPosition &other) {
  x += other.x;
  y += other.y;
  return *this;
}

IPosition &IPosition::operator-() {
  x *= -1;
  y *= -1;
  return *this;
}

IPosition IPosition::operator-(const IPosition &other) const {
  return IPosition{x - other.x, y - other.y};
}

IPosition &IPosition::operator-=(const IPosition &other) {
  x -= other.x;
  y -= other.y;
  return *this;
}

IPosition IPosition::operator*(IPosition::Int scalar) const {
  return IPosition{scalar * x, scalar * y};
}

IPosition &IPosition::operator*=(IPosition::Int scalar) {
  x *= scalar;
  y *= scalar;
  return *this;
}

IPosition IPosition::operator/(IPosition::Int scalar) const {
  return IPosition{x / scalar, y / scalar};
}

IPosition &IPosition::operator/=(IPosition::Int scalar) {
  x /= scalar;
  y /= scalar;
  return *this;
}

std::size_t hash_value(const IPosition &pos) {
  std::size_t seed = 0;
  boost::hash_combine(seed, pos.x);
  boost::hash_combine(seed, pos.y);
  return seed;
}

} // namespace aoc

aoc::IPosition operator*(const aoc::IPosition::Int scalar,
                         const aoc::IPosition &pos) {
  return pos * scalar;
}

namespace std {

std::size_t
hash<aoc::IPosition>::operator()(const aoc::IPosition &pos) const noexcept {
  return boost::hash<aoc::IPosition>{}(pos);
}

} // namespace std
