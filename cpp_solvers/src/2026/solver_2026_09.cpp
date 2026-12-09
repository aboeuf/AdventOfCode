#include <solvers.hpp>

#include <unordered_set>

#include <iostream>

namespace puzzle_2026_09 {

using namespace aoc::integer;

const auto debug_pos = Vector{1, 0};

using UInt = unsigned long long int;
using CD = CardinalDirection;

const auto printing_durations = std::unordered_map<char, UInt>{
    {'|', 2}, {'-', 3}, {'F', 5}, {'7', 7}, {'L', 11}, {'J', 13}};

inline bool doConnect(const CD dir, const char c) {
  switch (dir) {
  case CD::east:
    return c == '-' or c == 'F' or c == 'L';
  case CD::south:
    return c == '|' or c == 'L' or c == 'J';
  case CD::west:
    return c == '-' or c == 'J' or c == '7';
  case CD::north:
    return c == '|' or c == '7' or c == 'F';
  }
  std::unreachable();
}

inline bool isBlocked(const CD dir, const char c) {
  if (c == '#') {
    return true;
  }
  switch (dir) {
  case CD::east:
    return c == '|' or c == '7' or c == 'J';
  case CD::north:
    return c == '-' or c == 'L' or c == 'J';
  case CD::west:
    return c == '|' or c == 'L' or c == 'F';
  case CD::south:
    return c == '-' or c == '7' or c == 'F';
  }
  std::unreachable();
};

inline char getImposedShape(const std::unordered_map<CD, char> &neighbors,
                            bool debug = false) {
  if (neighbors.size() != 4) {
    throw std::invalid_argument(std::format(
        "getImposedShape: invalid size {} of neighbors", neighbors.size()));
  }
  for (const auto [dir, c] : neighbors) {
    if (c != '.' and c != '#' and
        printing_durations.find(c) == printing_durations.cend()) {
      throw std::invalid_argument(std::format(
          "getImposedShape: invalid character '{}' in neighbors", c));
    }
  }

  const auto do_connect_east = doConnect(CD::west, neighbors.at(CD::east));
  const auto do_connect_north = doConnect(CD::south, neighbors.at(CD::north));
  const auto do_connect_west = doConnect(CD::east, neighbors.at(CD::west));
  const auto do_connect_south = doConnect(CD::north, neighbors.at(CD::south));

  const auto can_connect_east =
      do_connect_east or neighbors.at(CD::east) == '.';
  const auto can_connect_north =
      do_connect_north or neighbors.at(CD::north) == '.';
  const auto can_connect_west =
      do_connect_west or neighbors.at(CD::west) == '.';
  const auto can_connect_south =
      do_connect_south or neighbors.at(CD::south) == '.';

  const auto blocked_east = isBlocked(CD::west, neighbors.at(CD::east));
  const auto blocked_north = isBlocked(CD::south, neighbors.at(CD::north));
  const auto blocked_west = isBlocked(CD::east, neighbors.at(CD::west));
  const auto blocked_south = isBlocked(CD::north, neighbors.at(CD::south));

  if (debug) {
    std::cout << std::format(
                     "                   {}   |   {}   |   {}   |   {}\n"
                     "getImposedShape: {} + {} | {} + {} | {} + {} | {} + {}\n"
                     "                   {}   |   {}   |   {}   |   {}\n",
                     neighbors.at(CD::south), int(do_connect_south),
                     int(can_connect_south), int(blocked_south),
                     neighbors.at(CD::west), neighbors.at(CD::east),
                     int(do_connect_west), int(do_connect_east),
                     int(can_connect_west), int(can_connect_east),
                     int(blocked_west), int(blocked_east),
                     neighbors.at(CD::north), int(do_connect_north),
                     int(can_connect_north), int(blocked_north))
              << std::endl;
  }

  if ((do_connect_east and do_connect_north) or
      (can_connect_east and can_connect_north and blocked_west and
       blocked_south)) {
    return 'F';
  }

  if ((do_connect_east and do_connect_west) or
      (can_connect_east and can_connect_west and blocked_north and
       blocked_south)) {
    return '-';
  }

  if ((do_connect_east and do_connect_south) or
      (can_connect_east and can_connect_south and blocked_north and
       blocked_west)) {
    return 'L';
  }

  if ((do_connect_north and do_connect_west) or
      (can_connect_north and can_connect_west and blocked_east and
       blocked_south)) {
    return '7';
  }

  if ((do_connect_north and do_connect_south) or
      (can_connect_north and can_connect_south and blocked_east and
       blocked_west)) {
    return '|';
  }

  if ((do_connect_west and do_connect_south) or
      (can_connect_west and can_connect_south and blocked_east and
       blocked_north)) {
    return 'J';
  }

  return 'x';
}

class CircuitBoard {
public:
  CircuitBoard(const std::string &input) {
    const auto lines = aoc::splitLines(input);
    auto y = Int{0};
    for (const auto line : lines) {
      m_height = std::max(m_height, y);
      auto x = Int{0};
      for (const auto c : line) {
        m_width = std::max(m_width, x);
        const auto pos = Vector{x, y};
        m_tiles.emplace(pos, c);
        if (c == '.') {
          m_damaged_tiles.emplace(x, y);
        } else if (c == '#') {
          m_obstructions.emplace(x, y);
        } else if (printing_durations.find(c) ==
                   std::cend(printing_durations)) {
          throw std::invalid_argument(
              std::format("unrecognized tile shape '{}'", c));
        }
        ++x;
      }
      ++y;
    }
    ++m_width;
    ++m_height;
    std::cout << std::format("Grid size: ({}x{})", m_width, m_height)
              << std::endl;

    auto progress = not m_damaged_tiles.empty();
    while (progress) {
      const auto initial_size = m_damaged_tiles.size();
      for (auto it = m_damaged_tiles.begin(); it != m_damaged_tiles.end();) {
        const auto &pos = *it;
        const auto debug = pos == debug_pos;
        const auto c = getImposedShape(getNeighbors(pos), debug);
        if (debug) {
          std::cout << "Imposed shape: " << c << std::endl;
        }
        if (c == 'x') {
          ++it;
        } else {
          m_tiles.at(pos).value = c;
          it = m_damaged_tiles.erase(it);
        }
        progress = m_damaged_tiles.size() < initial_size;
      }
    }
  }

  Int printingDuration() const {
    auto duration = Int{0};
    for (const auto &[pos, tile] : m_tiles) {
      const auto data_it = printing_durations.find(tile.value);
      if (data_it != printing_durations.cend()) {
        duration += (UInt{1000} * static_cast<UInt>(pos.x) +
                     static_cast<UInt>(pos.y) + 1) *
                    data_it->second;
      }
    }
    return duration;
  }

  std::deque<std::string> output() const {
    auto res = std::deque<std::string>{};
    for (auto y = Int{0}; y < m_height; ++y) {
      res.push_back({});
      res.back().reserve(m_width);
      for (auto x = Int{0}; x < m_width; ++x) {
        const auto pos = Vector{x, y};
        const auto it = m_tiles.find(pos);
        if (it == m_tiles.cend()) {
          throw std::invalid_argument(
              std::format("write: no tile at position {}", pos));
        }
        res.back().push_back(it->second.value);
      }
    }
    return res;
  }

private:
  struct Tile {
    Tile() = default;
    Tile(const char value) : value{value} {}
    char value{'x'};
  };

  std::unordered_map<CD, char> getNeighbors(const Vector &pos) const {
    const auto it = m_tiles.find(pos);
    if (it == m_tiles.cend()) {
      return {};
    }
    auto res = std::unordered_map<CD, char>{};
    for (const auto [type, delta] : cards) {
      const auto neighbor_it = m_tiles.find(pos + delta);
      res[type] =
          neighbor_it == m_tiles.cend() ? '#' : neighbor_it->second.value;
    }
    return res;
  }

  std::unordered_map<Vector, Tile> m_tiles;
  std::unordered_set<Vector> m_damaged_tiles;
  std::unordered_set<Vector> m_obstructions;
  Int m_width{-1};
  Int m_height{-1};
};

} // namespace puzzle_2026_09

namespace aoc {

Result solver_2026_09(const std::string &input) {
  const auto board = puzzle_2026_09::CircuitBoard(input);
  auto res = Result();
  res.part_one_solution = std::to_string(board.printingDuration());
  res.output = board.output();
  return res;
}

} // namespace aoc
