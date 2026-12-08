#include <integer_geometry.hpp>

#include <boost/container_hash/hash.hpp>

namespace aoc::integer {

Vector::Vector(Int x, Int y) : x{x}, y{y} {}

bool Vector::operator==(const Vector &other) const {
  return x == other.x and y == other.y;
}

Vector Vector::operator+(const Vector &other) const {
  return Vector{x + other.x, y + other.y};
}

Vector &Vector::operator+=(const Vector &other) {
  x += other.x;
  y += other.y;
  return *this;
}

Vector &Vector::operator-() {
  x *= -1;
  y *= -1;
  return *this;
}

Vector Vector::operator-(const Vector &other) const {
  return Vector{x - other.x, y - other.y};
}

Vector &Vector::operator-=(const Vector &other) {
  x -= other.x;
  y -= other.y;
  return *this;
}

Vector Vector::operator*(Int scalar) const {
  return Vector{scalar * x, scalar * y};
}

Vector &Vector::operator*=(Int scalar) {
  x *= scalar;
  y *= scalar;
  return *this;
}

Vector Vector::operator/(Int scalar) const {
  return Vector{x / scalar, y / scalar};
}

Vector &Vector::operator/=(Int scalar) {
  x /= scalar;
  y /= scalar;
  return *this;
}

std::size_t hash_value(const Vector &pos) {
  std::size_t seed = 0;
  boost::hash_combine(seed, pos.x);
  boost::hash_combine(seed, pos.y);
  return seed;
}

} // namespace aoc::integer

aoc::integer::Vector operator*(const aoc::integer::Int scalar,
                               const aoc::integer::Vector &pos) {
  return pos * scalar;
}

namespace std {

std::size_t hash<aoc::integer::Vector>::operator()(
    const aoc::integer::Vector &pos) const noexcept {
  return boost::hash<aoc::integer::Vector>{}(pos);
}

} // namespace std
