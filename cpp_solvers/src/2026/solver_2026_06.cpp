#include <integer_geometry.hpp>
#include <solvers.hpp>

#include <cmath>
#include <format>
#include <functional>
#include <unordered_set>

namespace puzzle_2026_06 {

using Position = aoc::IPosition;
using Int = typename Position::Int;
using ID = uint;
using Transform = std::function<Position(const Position &)>;

const auto transforms = std::array<Transform, 8>{
    [](const Position &pos) { return Position{+pos.x, +pos.y}; },
    [](const Position &pos) { return Position{-pos.x, +pos.y}; },
    [](const Position &pos) { return Position{+pos.x, -pos.y}; },
    [](const Position &pos) { return Position{-pos.x, -pos.y}; },
    [](const Position &pos) { return Position{+pos.y, +pos.x}; },
    [](const Position &pos) { return Position{-pos.y, +pos.x}; },
    [](const Position &pos) { return Position{+pos.y, -pos.x}; },
    [](const Position &pos) { return Position{-pos.y, -pos.x}; }};

class Grid {
public:
  Grid(const std::string &input) {
    auto graph = std::unordered_map<ID, std::unordered_set<ID>>{};
    const auto lines = aoc::splitLines(input);
    for (const auto &line : lines) {
      const auto tokens = aoc::split(line, '-');
      if (tokens.size() == 2) {
        const auto parent = aoc::toUInt(tokens.front());
        auto &children = graph.try_emplace(parent).first->second;
        for (const auto &child_str : aoc::split(tokens.back(), ',')) {
          const auto child = aoc::toUInt(child_str);
          children.insert(child);
          graph.try_emplace(child).first->second.insert(parent);
        }
      } else if (not parseExtraData(line)) {
        throw std::invalid_argument(
            std::format("cannot parse line \"{}\"", line));
      }
    }
    const auto nb_lights = static_cast<Int>(graph.size());
    m_square_side_length =
        static_cast<Int>(std::round(std::sqrt(static_cast<double>(nb_lights))));
    if (m_square_side_length * m_square_side_length != nb_lights) {
      throw std::invalid_argument(std::format(
          "cannot arrange {} lights into a square grid", nb_lights));
    }
    if (m_square_side_length % 2 == 0) {
      throw std::invalid_argument(std::format(
          "there is no middle light in a square of even side length {}",
          m_square_side_length));
    }
    const auto nb_expected_neighbors = [this](const Int i, const Int j) -> Int {
      const auto is_on_border_row = i == 0 or i + 1 >= m_square_side_length;
      const auto is_on_border_column = j == 0 or j + 1 >= m_square_side_length;
      if (is_on_border_row and is_on_border_column) {
        return 2u;
      }
      if (is_on_border_row or is_on_border_column) {
        return 3u;
      }
      return 4u;
    };
    const auto set = [this](const ID id, const Int i, const Int j) {
      const auto pos = Position{i, j};
      m_grid[pos] = id;
      m_coordinates[id] = pos;
    };
    auto remaining_ids = std::unordered_set<ID>{};
    for (const auto [id, _] : graph) {
      remaining_ids.insert(id);
    }
    for (auto i = Int{0}; i < m_square_side_length; ++i) {
      for (auto j = Int{0}; j < m_square_side_length; ++j) {
        for (auto it = remaining_ids.begin(); it != remaining_ids.end(); ++it) {
          const auto &neighbors = graph.at(*it);
          if (neighbors.size() != nb_expected_neighbors(i, j)) {
            continue;
          }
          if (i == 0 and j == 0) {
            set(*it, i, j);
            remaining_ids.erase(it);
            break;
          }
          const auto contains = [this, &neighbors](const Int i, const Int j) {
            return neighbors.find(at(i, j)) != std::cend(neighbors);
          };
          if (i == 0) {
            if (contains(0, j - 1)) {
              set(*it, i, j);
              remaining_ids.erase(it);
              break;
            }
          } else if (j == 0) {
            if (contains(i - 1, 0)) {
              set(*it, i, j);
              remaining_ids.erase(it);
              break;
            }
            continue;
          } else if (contains(i - 1, j) and contains(i, j - 1)) {
            set(*it, i, j);
            remaining_ids.erase(it);
            break;
          }
        }
        if (m_grid.find(Position{i, j}) == std::cend(m_grid)) {
          throw std::runtime_error(
              std::format("cannot find light at coordinates ({}, {})", i, j));
        }
      }
    }
    if (not remaining_ids.empty()) {
      throw std::runtime_error(
          std::format("failed to compute arrangement ({}/{} lights remaining)",
                      remaining_ids.size(), nb_lights));
    }
    if (m_coordinates.size() != nb_lights) {
      throw std::runtime_error(std::format(
          "failed to compute arrangement (only {}/{} lights placed)",
          m_coordinates.size(), nb_lights));
    }

    auto tf_index = 0u;
    auto deltas = std::vector<Position>();
    deltas.resize(3);
    for (; tf_index < 8u; ++tf_index) {
      for (auto id = ID{0}; id < ID{3}; ++id) {
        const auto transformed = transforms[tf_index](m_coordinates.at(id + 1));
        deltas[id] = m_expected[id] - transformed;
      }
      if (deltas[0] == deltas[1] and deltas[0] == deltas[2]) {
        break;
      }
    }

    if (tf_index == 8u) {
      throw std::runtime_error("cannot find compatible transformation");
    }

    const auto translation = deltas[0];
    m_transform = [tf_index, translation](const Position &pos) {
      return transforms[tf_index](pos) + translation;
    };
  }

  ID at(const Int i, const Int j) const { return m_grid.at(Position{i, j}); }

  ID midId() const {
    const auto mid_index = m_square_side_length / 2;
    return at(mid_index, mid_index);
  }

  Position transformed(const ID id) const {
    return m_transform(m_coordinates.at(id));
  }

  std::string partTwoSolution() const {
    const auto pos = transformed(m_part_two_id);
    return std::format("{},{}", pos.x, pos.y);
  }

private:
  bool parseExtraData(std::string line) {
    if (line.front() != '#') {
      return false;
    }
    line.erase(0, 1);
    const auto data = aoc::split(line, ',');
    if (data.size() != 7) {
      return false;
    }
    for (auto i = 0; i < 3; ++i) {
      m_expected[i].x = aoc::toInt(data[2 * i]);
      m_expected[i].y = aoc::toInt(data[2 * i + 1]);
    }
    m_part_two_id = aoc::toInt(data[6]);
    return true;
  }

  Int m_square_side_length;
  std::unordered_map<ID, Position> m_coordinates;
  std::unordered_map<Position, ID> m_grid;
  std::array<Position, 3> m_expected{Position{47, 30}, Position{29, 59},
                                     Position{56, 35}};
  ID m_part_two_id{2026};
  Transform m_transform;
};

} // namespace puzzle_2026_06

namespace aoc {

Result solver_2026_06(const std::string &input) {
  const auto grid = puzzle_2026_06::Grid(input);
  auto res = Result();
  res.part_one_solution = std::to_string(grid.midId());
  res.part_two_solution = grid.partTwoSolution();
  return res;
}

} // namespace aoc
