#include <integer_geometry.hpp>
#include <solvers.hpp>

#include <boost/container_hash/hash.hpp>

#include <algorithm>
#include <queue>
#include <unordered_set>

using namespace aoc::integer;

namespace puzzle_2026_10 {

using UInt = unsigned long long int;

struct Graph {
  std::vector<std::unordered_set<Vector>> connected_components{};
  std::unordered_map<Vector, std::unordered_set<Vector>> edges{};

  void addVertex(const Vector &pos) {
    auto connected = std::unordered_set<std::size_t>{};
    for (const auto &[_, delta] : cardinal_directions) {
      const auto npos = pos + delta;
      for (auto i = 0u; i < connected_components.size(); ++i) {
        if (connected_components[i].contains(npos)) {
          edges[pos].insert(npos);
          edges[npos].insert(pos);
          connected.insert(i);
        }
      }
    }
    const auto nb_connected = connected.size();
    if (nb_connected == 0u) {
      connected_components.emplace_back();
      connected_components.back().insert(pos);
      return;
    }
    if (nb_connected == 1u) {
      connected_components[*connected.begin()].insert(pos);
      return;
    }
    auto indices = std::vector<std::size_t>(connected.begin(), connected.end());
    std::ranges::sort(indices, std::greater<>{});
    const auto destination = indices.back();
    indices.pop_back();
    auto &component = connected_components.at(destination);
    component.insert(pos);
    for (const auto index : indices) {
      component.merge(connected_components.at(index));
      connected_components.erase(
          std::next(connected_components.begin(), index));
    }
  }
};

class SubRegion {
public:
  SubRegion(const Vector &robot, const Vector &shelter, const Graph &graph,
            const std::size_t index)
      : m_robot{robot}, m_shelter{shelter} {
    auto queue = std::queue<Vector>{};
    m_distance_to_shelter[m_shelter] = UInt{0};
    queue.push(m_shelter);
    while (not queue.empty()) {
      const auto top = queue.front();
      queue.pop();
      const auto next_distance = m_distance_to_shelter.at(top) + 1;
      auto neighbors_it = graph.edges.find(top);
      if (neighbors_it == graph.edges.end()) {
        continue;
      }
      for (const auto &npos : neighbors_it->second) {
        if (m_distance_to_shelter.try_emplace(npos, next_distance).second) {
          queue.push(npos);
        }
      }
    }
  }

  const Vector &robot() const { return m_robot; }

  const Vector &shelter() const { return m_shelter; }

  std::optional<UInt> distanceToShelter(const Vector &pos) const {
    const auto it = m_distance_to_shelter.find(pos);
    if (it == m_distance_to_shelter.cend()) {
      return {};
    }
    return it->second;
  }

private:
  Vector m_robot;
  Vector m_shelter;
  std::unordered_map<Vector, UInt> m_distance_to_shelter;
};

struct State {
  std::vector<Vector> robots{};
  UInt path_cost{0};
  UInt heuristic_cost{0};
  UInt total_cost{0};

  State() = default;

  bool operator==(const State &other) const { return robots == other.robots; }

  friend std::size_t hash_value(const State &state);
};

std::size_t hash_value(const State &state) {
  return boost::hash_unordered_range(state.robots.cbegin(),
                                     state.robots.cend());
}

} // namespace puzzle_2026_10

namespace std {

template <> struct hash<puzzle_2026_10::State> {
  std::size_t operator()(const puzzle_2026_10::State &state) const noexcept {
    return boost::hash<puzzle_2026_10::State>{}(state);
  }
};

} // namespace std

namespace puzzle_2026_10 {

enum class TransmissionMode { sequence, broadcast };

class Region {
public:
  Region(const std::deque<std::string>::const_iterator start,
         const std::deque<std::string>::const_iterator end) {
    auto paths = std::unordered_set<Vector>{};
    auto robots = std::unordered_set<Vector>{};
    auto shelters = std::unordered_set<Vector>{};
    for (auto [line, y] = std::make_pair(start, Int{0}); line != end;
         ++line, ++y) {
      for (auto x = Int{0}; x < static_cast<Int>(line->size()); ++x) {
        switch (line->at(x)) {
        case '.':
          paths.emplace(x, y);
          break;
        case '#':
          break;
        case '@':
          paths.emplace(x, y);
          robots.emplace(x, y);
          break;
        case 'S':
          paths.emplace(x, y);
          shelters.emplace(x, y);
          break;
        default:
          throw std::invalid_argument(
              std::format("unrecognized character '{}'", line->at(x)));
        }
      }
    }
    m_graph.connected_components.reserve(paths.size());
    for (const auto &pos : paths) {
      m_graph.addVertex(pos);
    }
    m_sub_regions.reserve(m_graph.connected_components.size());
    for (auto i = 0u; i < m_graph.connected_components.size(); ++i) {
      const auto &component = m_graph.connected_components[i];
      const auto robot_it = std::find_if(
          robots.cbegin(), robots.cend(),
          [&component](const Vector &pos) { return component.contains(pos); });
      if (robot_it == robots.cend()) {
        throw std::invalid_argument(
            std::format("cannot find robot for component {}", i));
      }
      const auto shelter_it = std::find_if(
          shelters.cbegin(), shelters.cend(),
          [&component](const Vector &pos) { return component.contains(pos); });
      if (shelter_it == shelters.cend()) {
        throw std::invalid_argument(
            std::format("cannot find shelter for component {}", i));
      }
      m_sub_regions.emplace_back(*robot_it, *shelter_it, m_graph, i);
      robots.erase(robot_it);
      shelters.erase(shelter_it);
    }
    if (not robots.empty()) {
      throw std::invalid_argument(
          std::format("failed to assign {} robot{} to a sub-region",
                      robots.size(), robots.size() > 1u ? "s" : ""));
    }
    if (not shelters.empty()) {
        throw std::invalid_argument(
            std::format("failed to assign {} shelter{} to a sub-region",
                        shelters.size(), shelters.size() > 1u ? "s" : ""));
    }
  }

  std::optional<UInt> nbMovesToShelter(TransmissionMode mode) const {
    if (mode == TransmissionMode::broadcast) {
      return nbMovesToShelterBroadcast();
    }
    auto nb_moves = UInt{0};
    for (const auto &sub_region : m_sub_regions) {
      const auto nb_moves_for_sub_region =
          sub_region.distanceToShelter(sub_region.robot());
      if (not nb_moves_for_sub_region.has_value()) {
        return {};
      }
      nb_moves += *nb_moves_for_sub_region;
    }
    return nb_moves;
  }

private:
  State makeChildState(const State &parent_state, const Vector &delta) const {
    auto child_state = State{};
    child_state.robots.reserve(parent_state.robots.size());
    for (auto i = 0u; i < parent_state.robots.size(); ++i) {
      auto child_pos = parent_state.robots[i] + delta;
      const auto neighbors_it = m_graph.edges.find(parent_state.robots[i]);
      if (neighbors_it == m_graph.edges.cend() or
          not neighbors_it->second.contains(child_pos)) {
        child_state.robots.emplace_back(parent_state.robots[i]);
      } else {
        child_state.robots.emplace_back(std::move(child_pos));
      }
    }
    child_state.path_cost = parent_state.path_cost + 1u;
    return child_state;
  }

  void setCost(State &state) const {
    for (auto i = 0u; i < state.robots.size(); ++i) {
      const auto distance_to_shelter =
          m_sub_regions[i].distanceToShelter(state.robots[i]);
      if (not distance_to_shelter.has_value()) {
        throw std::invalid_argument(
            std::format("sub-region of index {} does not contain a path from "
                        "robot position {} to its shelter at {}",
                        i, state.robots[i], m_sub_regions[i].shelter()));
      }
      state.heuristic_cost =
          std::max(state.heuristic_cost, *distance_to_shelter);
    }
    state.total_cost = state.path_cost + state.heuristic_cost;
  }

  std::optional<UInt> nbMovesToShelterBroadcast() const {
    auto root_state = State{};
    root_state.robots.reserve(m_sub_regions.size());
    for (const auto &sub_region : m_sub_regions) {
      root_state.robots.emplace_back(sub_region.robot());
    }
    setCost(root_state);
    const auto compare_costs = [](const State &lhs, const State &rhs) {
      return lhs.total_cost > rhs.total_cost;
    };
    auto open_set =
        std::priority_queue<State, std::vector<State>, decltype(compare_costs)>{
            compare_costs};
    auto cost_map = std::unordered_map<State, UInt>{};
    cost_map.try_emplace(root_state, root_state.path_cost);
    open_set.emplace(std::move(root_state));
    while (not open_set.empty()) {
      const auto top = open_set.top();
      open_set.pop();
      if (top.path_cost > cost_map.at(top)) {
        continue;
      }
      if (top.heuristic_cost == 0u) {
        return top.path_cost;
      }
      for (const auto [_, delta] : cardinal_directions) {
        auto child = makeChildState(top, delta);
        auto [child_map_it, is_new] =
            cost_map.try_emplace(child, child.path_cost);
        if (is_new or child.path_cost < child_map_it->second) {
          child_map_it->second = child.path_cost;
          setCost(child);
          open_set.emplace(std::move(child));
        }
      }
    }
    return {};
  }

  Graph m_graph;
  std::vector<SubRegion> m_sub_regions;
};

class Regions {
public:
  Regions(const std::string &input) {
    const auto lines = aoc::splitLines(input, false);
    for (auto start = lines.cbegin(); start != lines.cend();) {
      const auto end =
          std::find_if(std::next(start), lines.cend(),
                       [](const std::string &line) { return line.empty(); });
      m_regions.emplace_back(start, end);
      if (end == lines.end()) {
        break;
      }
      start = std::next(end);
    }
  }

  std::string toShelterCost(TransmissionMode mode) const {
    auto cost = UInt{1};
    for (const auto &region : m_regions) {
      const auto nb_moves = region.nbMovesToShelter(mode);
      if (not nb_moves.has_value()) {
        return "FAILURE";
      }
      cost *= *nb_moves;
    }
    return std::to_string(cost);
  }

private:
  std::deque<Region> m_regions;
};

} // namespace puzzle_2026_10

namespace aoc {

Result solver_2026_10(const std::string &input) {
  const auto regions = puzzle_2026_10::Regions(input);
  auto res = Result();
  res.part_one_solution =
      regions.toShelterCost(puzzle_2026_10::TransmissionMode::sequence);
  res.part_two_solution =
      regions.toShelterCost(puzzle_2026_10::TransmissionMode::broadcast);
  return res;
}

} // namespace aoc
