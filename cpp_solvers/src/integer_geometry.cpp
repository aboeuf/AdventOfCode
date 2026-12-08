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

namespace aoc::integer {

AABB::AABB(Int xmin, Int xmax, Int ymin, Int ymax)
    : m_xmin{xmin}, m_xmax{xmax}, m_ymin{ymin}, m_ymax{ymax} {
  if (m_xmin > m_xmax) {
    throw std::invalid_argument(
        std::format("AABB: xmin = {} > {} = xmax", m_xmin, m_xmax));
  }
  if (m_ymin > m_ymax) {
    throw std::invalid_argument(
        std::format("AABB: ymin = {} > {} = ymax", m_ymin, m_ymax));
  }
}

const Int &AABB::xmin() const { return m_xmin; }

const Int &AABB::xmax() const { return m_xmax; }

const Int &AABB::ymin() const { return m_ymin; }

const Int &AABB::ymax() const { return m_ymax; }

Int AABB::width() const { return m_xmax - m_xmin; }

Int AABB::height() const { return m_ymax - m_ymin; }

Vector AABB::bottomLeft() const { return Vector{m_xmin, m_ymin}; }

Vector AABB::bottomRight() const { return Vector{m_xmax, m_ymin}; }

Vector AABB::topLeft() const { return Vector{m_xmin, m_ymax}; }

Vector AABB::topRight() const { return Vector{m_xmax, m_ymax}; }

bool AABB::operator==(const AABB &other) const {
  return m_xmin == other.xmin() and m_xmax == other.xmax() and
         m_ymin == other.ymin() and m_ymax == other.ymax();
}

std::size_t hash_value(const AABB &box) {
  std::size_t seed = 0;
  boost::hash_combine(seed, box.xmin());
  boost::hash_combine(seed, box.xmax());
  boost::hash_combine(seed, box.ymin());
  boost::hash_combine(seed, box.ymax());
  return seed;
}

} // namespace aoc::integer
