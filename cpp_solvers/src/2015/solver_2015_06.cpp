#include <integer_aabb_plannar_arrangement.hpp>
#include <solvers.hpp>

#include <format>
#include <iostream>
#include <unordered_set>

namespace puzzle_2015_06 {

using Int = unsigned long long int;

class Grid {
public:
  Grid(const std::string &input) {
    auto arrangement = aoc::integer::AABBPlannarArrangement{};
    auto faces_on = std::unordered_set<aoc::dcel::Index>{};
    // auto brightnesses = aoc::decel::IndexMap<Int>{};
    const auto lines = aoc::splitLines(input);
    auto i = 0;
    for (const auto &line : lines) {
      if (const auto matches = aoc::RegExMatches(
              R"((turn on|turn off|toggle) (\d+),(\d+) through (\d+),(\d+))",
              line, 5)) {
        const auto result = arrangement.incorporate(aoc::integer::AABB{
            aoc::toUInt(matches[1]), aoc::toUInt(matches[3]),
            aoc::toUInt(matches[2]), aoc::toUInt(matches[4])});
        // const auto toggle = matches[0] == "toggle";
        // const auto turn_on = matches[0] == "turn on";
        // const auto turn_off = matches[0] == "turn off";
        // auto new_faces_on = std::unordered_set<aoc::dcel::Index>{};
        // for (const auto &[index, data] : result) {

        // }
        // std::swap(new_faces_on, new_faces_on);
        std::cout << i++ << "/" << lines.size() << " -> " << result.size()
                  << "/" << arrangement.mesh().faces.size() << std::endl;
      } else {
        throw std::invalid_argument(
            std::format("failed to parse line \"{}\"", line));
      }
    }
    for (const auto &[index, area] : arrangement.areas()) {
      if (faces_on.find(index) != faces_on.end()) {
        m_area_on += area;
      }
    }
  }

  Int areaOn() const { return m_area_on; }
  Int totalBrightness() const { return m_total_brightness; }

private:
  Int m_area_on{0};
  Int m_total_brightness{0};
};

} // namespace puzzle_2015_06

namespace aoc {

Result solver_2015_06(const std::string &input) {
  const auto grid = puzzle_2015_06::Grid(input);
  auto res = Result();
  res.part_one_solution = std::to_string(grid.areaOn());
  res.part_two_solution = std::to_string(grid.totalBrightness());
  return res;
}

} // namespace aoc
