#pragma once

#include <functional>
#include <geometry.hpp>
#include <integer_geometry.hpp>
#include <utils.hpp>

namespace aoc {

struct DisplayStyle {
  double edge_line_width;
  std::string edge_color;
  std::string face_color;
};

template <typename ObjectType> struct DisplayObject {
  ObjectType object;
  DisplayStyle style;
};

struct Display {
  std::deque<DisplayObject<Rectangle>> rectangles;
  std::deque<DisplayObject<Polygon>> polygons;
};

struct Result {
  Result() : success{true} {}

  Result(const std::string &error_message) : success{false} {
    part_one_solution = "ERROR";
    part_two_solution = "ERROR";
    output.emplace_back(error_message);
  }

  bool success;
  std::string part_one_solution;
  std::string part_two_solution;
  std::deque<std::string> output;
  Display display;
};

using Solver = std::function<Result(const std::string &)>;

} // namespace aoc
