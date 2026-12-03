#include <solvers.hpp>

#include <cstddef>
#include <functional>
#include <unordered_set>

namespace puzzle_2026_03 {

struct Tree {
  std::size_t x;
  std::size_t y;

  bool operator==(const Tree &other) const noexcept {
    return x == other.x && y == other.y;
  }
};

} // namespace puzzle_2026_03

template <> struct std::hash<puzzle_2026_03::Tree> {
  std::size_t operator()(const puzzle_2026_03::Tree &tree) const noexcept {
    std::size_t h1 = std::hash<std::size_t>{}(tree.x);
    std::size_t h2 = std::hash<std::size_t>{}(tree.y);
    return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
  }
};

namespace puzzle_2026_03 {

class Grid {
public:
  Grid(const std::string &input) {
    const auto lines = aoc::splitLines(input);
    m_height = std::size(lines);
    for (auto y = std::size_t{0}; y < m_height; ++y) {
      m_width = std::max(m_width, std::size(lines[y]));
      for (auto x = std::size_t{0}; x < std::size(lines[y]); ++x) {
        if (lines[y][x] == '#') {
          m_trees.emplace(x, y);
        }
      }
    }
  }

  std::size_t nbTrees() const { return m_trees.size(); }

  std::size_t nbGridAlignedSquares() const {
    auto nb_squares = std::size_t{0u};
    for (const auto &tree : m_trees) {
      const auto max_square_size =
          std::min(m_width - tree.x, m_height - tree.y);
      for (auto i = std::size_t{1}; i < max_square_size; ++i) {
        const auto top_right = Tree{tree.x + i, tree.y};
        if (m_trees.find(top_right) == m_trees.cend()) {
          continue;
        }
        const auto bottom_left = Tree{tree.x, tree.y + i};
        if (m_trees.find(bottom_left) == m_trees.cend()) {
          continue;
        }
        const auto bottom_right = Tree{tree.x + i, tree.y + i};
        if (m_trees.find(bottom_right) == m_trees.cend()) {
          continue;
        }
        ++nb_squares;
      }
    }
    return nb_squares;
  }

  std::size_t nbRotatedSquares() const {
    auto nb_squares = std::size_t{0u};
    for (const auto &tree : m_trees) {
      for (auto dx = std::size_t{1}; dx < m_width - tree.x; ++dx) {
        for (auto dy = std::size_t{1}; dy < m_height - tree.y; ++dy) {
          if (dy > tree.x or tree.y + dx + dy >= m_height) {
            continue;
          }
          const auto top_right = Tree{tree.x + dx, tree.y + dy};
          if (m_trees.find(top_right) == m_trees.cend()) {
            continue;
          }
          const auto bottom_left = Tree{tree.x - dy, tree.y + dx};
          if (m_trees.find(bottom_left) == m_trees.cend()) {
            continue;
          }
          const auto bottom_right =
              Tree{bottom_left.x + dx, bottom_left.y + dy};
          if (m_trees.find(bottom_right) == m_trees.cend()) {
            continue;
          }
          ++nb_squares;
        }
      }
    }
    return nb_squares;
  }

  std::size_t nbSquares() const {
    return nbGridAlignedSquares() + nbRotatedSquares();
  }

private:
  std::unordered_set<Tree> m_trees;
  std::size_t m_width{0};
  std::size_t m_height{0};
};

} // namespace puzzle_2026_03

namespace aoc {

Result solver_2026_03(const std::string &input) {
  const auto grid = puzzle_2026_03::Grid(input);
  auto res = Result();
  res.part_one_solution = std::to_string(grid.nbGridAlignedSquares());
  res.part_two_solution = std::to_string(grid.nbSquares());
  return res;
}

} // namespace aoc
