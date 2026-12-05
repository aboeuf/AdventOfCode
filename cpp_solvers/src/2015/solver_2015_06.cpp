#include <integer_geometry.hpp>
#include <solvers.hpp>

#include <format>

namespace puzzle_2015_06 {

using Int = unsigned long long int;

struct Instruction {
  enum class Type { turn_on, turn_off, toggle };

  Instruction(const std::string &input) {
    if (const auto matches = aoc::RegExMatches(
            R"((turn on|turn off|toggle) (\d+),(\d+) through (\d+),(\d+))",
            input, 5)) {
      if (matches[0] == "toggle") {
        type = Type::toggle;
      } else if (matches[0] == "turn on") {
        type = Type::turn_on;
      } else {
        type = Type::turn_off;
      }
      xmin = aoc::toUInt(matches[1]);
      ymin = aoc::toUInt(matches[2]);
      xmax = aoc::toUInt(matches[3]);
      ymax = aoc::toUInt(matches[4]);
    } else {
      throw std::invalid_argument(
          std::format("failed to parse instruction \"{}\"", input));
    }
  }

  Type type;
  uint xmin;
  uint ymin;
  uint xmax;
  uint ymax;
};

struct LightState {
  bool on;
  Int brightness;
};

class Grid {
public:
  Grid(const std::string &input) {
    auto grid = std::unordered_map<aoc::IPosition, LightState>{};
    const auto lines = aoc::splitLines(input);
    for (const auto &line : lines) {
      const auto instruction = Instruction{line};
      const auto is_increasing =
          instruction.type != Instruction::Type::turn_off;
      const auto increase_value =
          instruction.type != Instruction::Type::toggle ? Int{1} : Int{2};
      for (auto x = instruction.xmin; x <= instruction.xmax; ++x) {
        for (auto y = instruction.ymin; y <= instruction.ymax; ++y) {
          const auto pos = aoc::IPosition{x, y};
          auto it = grid.find(pos);
          if (it == grid.end()) {
            if (is_increasing) {
              grid[pos] = LightState{false, increase_value};
            }
          } else {
            auto &state = it->second;
            if (instruction.type == Instruction::Type::turn_off) {
              state.on = false;
              if (state.brightness > 0) {
                --state.brightness;
              }
              if (state.brightness == 0) {
                grid.erase(it);
              }
            } else if (instruction.type == Instruction::Type::turn_on) {
              state.on = true;
              ++state.brightness;
            } else {
              state.on = not state.on;
              state.brightness += 2;
            }
          }
        }
      }
    }
    for (const auto &[_, state] : grid) {
      if (state.on) {
        ++m_nb_on;
      }
      m_total_brightness += state.brightness;
    }
  }

  Int nbOn() const { return m_nb_on; }
  Int totalBrightness() const { return m_total_brightness; }

private:
  Int m_nb_on{0};
  Int m_total_brightness{0};
};

} // namespace puzzle_2015_06

namespace aoc {

Result solver_2015_06(const std::string &input) {
  const auto grid = puzzle_2015_06::Grid(input);
  auto res = Result();
  res.part_one_solution = std::to_string(grid.nbOn());
  res.part_two_solution = std::to_string(grid.totalBrightness());
  return res;
}

} // namespace aoc
