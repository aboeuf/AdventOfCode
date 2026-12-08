#pragma once

#include <dcel.hpp>
#include <integer_geometry.hpp>
#include <set>

namespace aoc::integer {

using namespace dcel;

class AABBPlannarArrangement {
public:
  AABBPlannarArrangement();
  AABBPlannarArrangement(const AABB &box);

  OverlayResult incorporate(const AABB &box);

private:
  std::pair<Index, bool> addVertex(const Vector &coordinates);

  Mesh m_mesh;
  IndexMap<Vector> m_index_to_coordinates;
  std::unordered_map<Vector, Index> m_coordinates_to_index;
  std::set<Index, IndexComparator> m_sorted_vertices;
};

} // namespace aoc::integer
