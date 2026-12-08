#include <integer_plannar_arrangement.hpp>

namespace aoc::integer {

namespace {

inline IndexComparator makeComp(IndexMap<Vector> *map) {
  return [map](const Index &lhs, const Index &rhs) {
    const auto &lhs_coordinates = map->at(lhs);
    const auto &rhs_coordinates = map->at(rhs);
    if (lhs_coordinates.y == rhs_coordinates.y) {
      return lhs_coordinates.x < rhs_coordinates.x;
    }
    return lhs_coordinates.y > rhs_coordinates.y;
  };
}

} // namespace

AABBPlannarArrangement::AABBPlannarArrangement()
    : m_mesh{}, m_index_to_coordinates{}, m_coordinates_to_index{},
      m_sorted_vertices{makeComp(&m_index_to_coordinates)} {}

AABBPlannarArrangement::AABBPlannarArrangement(const AABB &box)
    : AABBPlannarArrangement{} {
  m_mesh.vertices.reserve(4);
  addVertex(box.bottomLeft());
  addVertex(box.bottomRight());
  addVertex(box.topRight());
  addVertex(box.topLeft());

  m_mesh.edges.resize(8);
  for (auto i = 0; i < 4; ++i) {
    m_mesh.vertices[i].incident_edge = 2 * i;
    m_mesh.edges[2 * i].origin = i;
    m_mesh.edges[2 * i + 1].origin = i == 3 ? 0 : i + 1;
    m_mesh.edges[2 * i].twin = 2 * i + 1;
    m_mesh.edges[2 * i + 1].twin = 2 * i;
    m_mesh.edges[2 * i].prev = i == 0 ? 6 : 2 * (i - 1);
    m_mesh.edges[2 * i + 1].prev = i == 3 ? 1 : 2 * (i + 1) + 1;
    m_mesh.edges[2 * i].next = i == 3 ? 0 : 2 * (i + 1);
    m_mesh.edges[2 * i + 1].prev = i == 0 ? 7 : 2 * (i - 1) + 1;
    m_mesh.edges[2 * i].incident_face = 0;
    m_mesh.edges[2 * i + 1].incident_face = 1;
  }

  m_mesh.faces.resize(2);
  m_mesh.faces[0].outer_component = 0;
}

OverlayResult AABBPlannarArrangement::incorporate(const AABB & /*box*/) {
  // TODO: implement overlay computation
  return {};
}

std::pair<Index, bool>
AABBPlannarArrangement::addVertex(const Vector &coordinates) {
  const auto new_index = m_mesh.vertices.size();
  const auto [it, is_new] =
      m_coordinates_to_index.try_emplace(coordinates, m_mesh.vertices.size());
  if (is_new) {
    m_mesh.vertices.emplace_back();
    m_index_to_coordinates[new_index] = coordinates;
    m_sorted_vertices.insert(new_index);
  }
  return std::make_pair(it->second, is_new);
}

} // namespace aoc::integer
