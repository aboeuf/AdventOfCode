#include <solvers.hpp>
#include <unordered_set>

namespace puzzle_2026_09 {

using namespace aoc::integer;

using UInt = unsigned long long int;
using CD = CardinalDirection;

struct Tile {
  char label;
  std::unordered_set<Vector> neighbors;
  std::unordered_set<Vector> possible_connections;
  std::optional<Vector> cc;
};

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
          "getImposedShape: invaliosd character '{}' in neighbors", c));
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
    // Parse input and instanciate raw ciruit board
    const auto lines = aoc::splitLines(input);
    auto damaged_tiles = std::unordered_set<Vector>{};
    auto nb_obstructions = 0u;
    auto y = Int{0};
    for (const auto line : lines) {
      m_height = std::max(m_height, y);
      auto x = Int{0};
      for (const auto c : line) {
        m_width = std::max(m_width, x);
        const auto pos = Vector{x, y};
        m_tiles.emplace(pos, c);
        if (c == '.') {
          damaged_tiles.emplace(x, y);
        } else if (c == '#') {
          ++nb_obstructions;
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

    // First naive fix of damaged tiles.
    auto progress = not damaged_tiles.empty();
    while (progress) {
      const auto initial_size = damaged_tiles.size();
      for (auto it = damaged_tiles.begin(); it != damaged_tiles.end();) {
        const auto &pos = *it;
        const auto c = getImposedShape(getNeighbors(pos));
        if (c == 'x') {
          ++it;
        } else {
          m_tiles.at(pos).label = c;
          it = damaged_tiles.erase(it);
        }
        progress = damaged_tiles.size() < initial_size;
      }
    }
    m_printing_duration_estimation = printingDuration();

    // Compute graph
    for (auto &[pos, tile] : m_tiles) {
      for (const auto &[dir, delta] : cardinal_directions) {
        const auto npos = pos + delta;
        const auto nit = m_tiles.find(npos);
        if (nit == m_tiles.cend()) {
          continue;
        }
        auto &ntile = nit->second;
        if (doConnect(dir, tile.label) or
            doConnect(oppositeDirection(dir), ntile.label)) {
          tile.neighbors.insert(npos);
          ntile.neighbors.insert(pos);
          if (tile.neighbors.size() > 2u or ntile.neighbors.size() > 2u) {
            throw std::runtime_error("too many neighbors");
          }
        }
      }
    }

    // Compute connected components
    for (const auto &pos : damaged_tiles) {
      auto &tile = at(pos);
      if (tile.neighbors.empty()) {
        continue;
      }
      if (tile.neighbors.size() != 1u) {
        throw std::runtime_error(
            std::format("expected less than 2 neighbors for tile {} (got {})",
                        pos, tile.neighbors.size()));
      }
      auto prev = pos;
      auto next = *tile.neighbors.begin();
      while (next != pos) {
        if (at(next).neighbors.empty()) {
          throw std::runtime_error(
              std::format("tile {} has no neighbors in graph", next));
        }
        if (not at(next).neighbors.contains(prev)) {
          throw std::runtime_error(std::format(
              "tile {} should have tile {} as its neighbor in graph", next,
              prev));
        }
        if (at(next).neighbors.size() == 1u) {
          break;
        }
        if (at(next).neighbors.size() != 2u) {
          throw std::runtime_error(std::format(
              "tile {} has {} neighbors in graph (expected less than three)",
              next, at(next).neighbors.size()));
        }
        if (*at(next).neighbors.begin() == prev) {
          prev = next;
          next = *std::next(at(next).neighbors.begin());
        } else {
          prev = next;
          next = *at(next).neighbors.begin();
        }
      }
      if (next == pos) {
        throw std::runtime_error(std::format("loop detected at tile {}", pos));
      }
      tile.cc = next;
      at(next).cc = pos;
    }

    // Compute possible connections
    for (auto it = damaged_tiles.begin(); it != damaged_tiles.end(); ++it) {
      const auto &pos = *it;
      auto &tile = at(pos);
      for (const auto &[_, delta] : cardinal_directions) {
        const auto npos = pos + delta;
        if (tile.cc == npos or not m_tiles.contains(npos)) {
          continue;
        }
        auto &ntile = at(npos);
        if (ntile.cc != pos and ntile.label == '.' and
            ntile.neighbors.size() < 2u) {
          tile.possible_connections.insert(npos);
          ntile.possible_connections.insert(pos);
        }
      }
    }

    // Repair circuit
    auto iteration_index = 0u;
    progress = true;
    while (progress) {
      const auto initial_size = damaged_tiles.size();
      for (auto it = damaged_tiles.begin(); it != damaged_tiles.end();) {
        const auto &pos = *it;
        const auto &tile = at(pos);
        if (tile.label != '.') {
          it = damaged_tiles.erase(it);
          continue;
        }
        if (tile.possible_connections.size() == 2u and
        tile.neighbors.empty()) {
          const auto nposA = *tile.possible_connections.begin();
          const auto nposB = *std::next(tile.possible_connections.begin());
          connectTiles(pos, nposA);
          connectTiles(pos, nposB);
          it = damaged_tiles.erase(it);
        } else if (tile.possible_connections.size() == 1u and
            tile.neighbors.size() == 1u) {
          const auto npos = *tile.possible_connections.begin();
          connectTiles(pos, npos);
          it = damaged_tiles.erase(it);
        } else {
          ++it;
        }
      }
      const auto updated_size = damaged_tiles.size();
      if (updated_size == 2u) {
        const auto posA = *damaged_tiles.begin();
        const auto posB = *std::next(damaged_tiles.begin());
        connectTiles(posA, posB);
        damaged_tiles.clear();
        progress = false;
      } else {
        progress = updated_size < initial_size;
      }
    }

    if (not damaged_tiles.empty()) {
      throw std::runtime_error(
          std::format("failed to repair {} tile{}", damaged_tiles.size(),
                      damaged_tiles.size() > 1u ? "s" : ""));
    }

    m_actual_printing_duration = printingDuration();
  }

  UInt printingDurationEstimation() const {
    return m_printing_duration_estimation;
  }

  UInt actualPrintingDuration() const { return m_actual_printing_duration; }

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
        res.back().push_back(it->second.label);
      }
    }
    return res;
  }

private:
  std::unordered_map<CD, char> getNeighbors(const Vector &pos) const {
    const auto it = m_tiles.find(pos);
    if (it == m_tiles.cend()) {
      return {};
    }
    auto res = std::unordered_map<CD, char>{};
    for (const auto [type, delta] : cardinal_directions) {
      const auto neighbor_it = m_tiles.find(pos + delta);
      res[type] =
          neighbor_it == m_tiles.cend() ? '#' : neighbor_it->second.label;
    }
    return res;
  }

  UInt printingDuration() const {
    auto duration = UInt{0};
    for (const auto &[pos, tile] : m_tiles) {
      const auto data_it = printing_durations.find(tile.label);
      if (data_it != printing_durations.cend()) {
        duration += (UInt{1000} * static_cast<UInt>(pos.x) +
                     static_cast<UInt>(pos.y) + 1) *
                    data_it->second;
      }
    }
    return duration;
  }

  void setLabel(const Vector &pos) {
    auto &tile = at(pos);
    if (tile.label != '.') {
      throw std::invalid_argument(
          std::format("setLabel: trying to set label for undamaged or "
                      "obstructed tile at position {}",
                      pos));
    }
    auto directions = std::unordered_set<CardinalDirection>{};
    for (const auto &neighbor : tile.neighbors) {
      const auto &ntile = at(neighbor);
      const auto delta = neighbor - pos;
      if ((std::abs(delta.x) != 1 or delta.y != 0) and
          (std::abs(delta.y) != 1 or delta.x != 0)) {
        throw std::invalid_argument(
            std::format("setLabel: invalid neighbor position difference {}"
                        "for neighbor at position {} of tile "
                        "at position {}",
                        delta, neighbor, pos));
      }
      const auto direction = getCardinalDirection(neighbor - pos);
      if (not direction.has_value()) {
        throw std::invalid_argument(
            std::format("setLabel: cannot determine cardinal direction for a "
                        "position difference {} "
                        "for neighbor at position {} of tile "
                        "at position {}",
                        delta, neighbor, pos));
      }
      directions.insert(*direction);
    }
    if (directions.size() != 2) {
      throw std::invalid_argument(
          std::format("setLabel: retreived {} neighbors directions for tile "
                      "at position {} (expected exactly "
                      "two)",
                      directions.size(), pos));
    }
    tile.label = [&directions]() -> char {
      if (directions.contains(CardinalDirection::east)) {
        if (directions.contains(CardinalDirection::north)) {
          return 'F';
        }
        if (directions.contains(CardinalDirection::west)) {
          return '-';
        }
        if (directions.contains(CardinalDirection::south)) {
          return 'L';
        }
        throw std::invalid_argument("setLabel: invalid directions");
      }
      if (directions.contains(CardinalDirection::north)) {
        if (directions.contains(CardinalDirection::west)) {
          return '7';
        }
        if (directions.contains(CardinalDirection::south)) {
          return '|';
        }
        throw std::invalid_argument("setLabel: invalid directions");
      }
      if (directions.contains(CardinalDirection::west)) {
        if (directions.contains(CardinalDirection::south)) {
          return 'J';
        }
      }
      throw std::invalid_argument("setLabel: invalid directions");
    }();
  }

  void connectTilesDirected(const Vector &from, const Vector &to) {
    auto &from_tile = at(from);
    from_tile.neighbors.insert(to);
    at(to).possible_connections.erase(from);
    if (from_tile.neighbors.size() < 2u) {
      return;
    }
    for (const auto &npos : from_tile.possible_connections) {
      at(npos).possible_connections.erase(from);
    }
    from_tile.possible_connections.clear();
    setLabel(from);
  };

  void ccConnect(const Vector &posA, const Vector &posB) {
    auto &tileA = at(posA);
    auto &tileB = at(posB);
    if (tileA.cc.has_value() and tileB.cc.has_value()) {
      const auto ccA = *tileA.cc;
      const auto ccB = *tileB.cc;
      auto &tile_at_ccA = at(ccA);
      auto &tile_at_ccB = at(ccB);
      tile_at_ccA.cc = ccB;
      tile_at_ccB.cc = ccA;
      tile_at_ccA.possible_connections.erase(ccB);
      tile_at_ccB.possible_connections.erase(ccA);
      tileA.cc.reset();
      tileB.cc.reset();
      return;
    }
    if (tileA.cc.has_value()) {
      const auto ccA = *tileA.cc;
      auto &tile_at_ccA = at(ccA);
      tile_at_ccA.cc = posB;
      tileB.cc = ccA;
      tile_at_ccA.possible_connections.erase(posB);
      tileB.possible_connections.erase(ccA);
      tileA.cc.reset();
      return;
    }
    if (tileB.cc.has_value()) {
      const auto ccB = *tileB.cc;
      auto &tile_at_ccB = at(ccB);
      tileA.cc = ccB;
      tile_at_ccB.cc = posA;
      tileA.possible_connections.erase(ccB);
      tile_at_ccB.possible_connections.erase(posA);
      tileB.cc.reset();
      return;
    }
    tileA.cc = posB;
    tileB.cc = posA;
  }

  void connectTiles(const Vector &posA, const Vector &posB) {
    ccConnect(posA, posB);
    connectTilesDirected(posA, posB);
    connectTilesDirected(posB, posA);
  };

  Tile &at(const Vector &pos) {
    auto tile_it = m_tiles.find(pos);
    if (tile_it == m_tiles.end()) {
      throw std::invalid_argument(std::format("cannot find tile {}", pos));
    }
    return tile_it->second;
  }

  std::unordered_map<Vector, Tile> m_tiles;

  Int m_width{-1};
  Int m_height{-1};

  UInt m_printing_duration_estimation;
  UInt m_actual_printing_duration{0};
};

} // namespace puzzle_2026_09

namespace aoc {

Result solver_2026_09(const std::string &input) {
  const auto board = puzzle_2026_09::CircuitBoard(input);
  auto res = Result();
  res.part_one_solution = std::to_string(board.printingDurationEstimation());
  res.part_two_solution = std::to_string(board.actualPrintingDuration());
  res.output = board.output();
  return res;
}

} // namespace aoc
