#include <integer_geometry.hpp>
#include <solvers.hpp>

#include <format>
#include <unordered_set>

namespace puzzle_2015_03 {

const auto directions =
    std::unordered_map<char, aoc::IPosition>{{'^', aoc::IPosition{0, 1}},
                                             {'>', aoc::IPosition{1, 0}},
                                             {'v', aoc::IPosition{0, -1}},
                                             {'<', aoc::IPosition{-1, 0}}};

class Directions {
public:
  Directions(const std::string &input) {
    const auto lines = aoc::splitLines(input);
    if (lines.size() != 1) {
      throw std::invalid_argument(
          std::format("number of lines should be one (got {})", lines.size()));
    }
    m_directions = lines.front();
  }

  std::size_t nbVisitedHouses(const std::size_t nb_agents) const {
    if (nb_agents == 0u) {
      throw std::invalid_argument(
          "number of agents must be at least one (got zero)");
    }
    auto agents = std::vector<aoc::IPosition>(nb_agents);
    auto visited_house = std::unordered_set<aoc::IPosition>{};
    visited_house.insert(aoc::IPosition{});
    auto agent_it = std::begin(agents);
    for (const auto c : m_directions) {
      const auto dir_it = directions.find(c);
      if (dir_it == std::cend(directions)) {
        throw std::invalid_argument(
            std::format("unrecognized direction '{}'", c));
      }
      *agent_it += dir_it->second;
      visited_house.insert(*agent_it);
      ++agent_it;
      if (agent_it == std::end(agents)) {
        agent_it = std::begin(agents);
      }
    }
    return std::size(visited_house);
  }

private:
  std::string m_directions;
};

} // namespace puzzle_2015_03

namespace aoc {

Result solver_2015_03(const std::string &input) {
  const auto directions = puzzle_2015_03::Directions(input);
  auto res = Result();
  res.part_one_solution = std::to_string(directions.nbVisitedHouses(1));
  res.part_two_solution = std::to_string(directions.nbVisitedHouses(2));
  return res;
}

} // namespace aoc
