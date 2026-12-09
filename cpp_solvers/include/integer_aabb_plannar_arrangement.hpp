#pragma once

#include <dcel.hpp>
#include <integer_geometry.hpp>

#include <array>
#include <limits>

namespace aoc::integer {

using namespace dcel;

class AABBPlannarArrangement {
public:
  struct NewFaceData {
    std::optional<Index> from_existing;
    bool inside_box;
  };

  // Newly allocated bounded face IDs in the updated mesh.
  using OverlayResult = IndexMap<NewFaceData>;

  AABBPlannarArrangement();
  AABBPlannarArrangement(const AABB &box);

  // Keep one ID per old face, preferring a piece outside the box on a split.
  OverlayResult incorporate(const AABB &box);

  const Mesh &mesh() const;
  const std::unordered_map<Vector, Index> &coordinates() const;

  IndexMap<Int> areas() const;

private:
  static constexpr Index no_index = std::numeric_limits<Index>::max();

  struct Boundary {
    Index corner;
    Index face{no_index};
    // Old face for an outer boundary, neighboring boundary otherwise.
    Index related{no_index};
    bool outer;
    bool inside_box{false};
  };

  struct ActiveEdges {
    Index edge{no_index};
    Index old_edge{no_index};
  };

  struct OverlayWorkspace {
    std::array<std::vector<Int>, 4> box_cuts;
    std::vector<std::pair<Index, Index>> split_origins;
    std::vector<std::array<Index, 4>> outgoing;
    std::vector<Index> new_vertices;
    std::vector<Index> next_edges;
    std::vector<Index> edge_boundaries;
    std::vector<Boundary> boundaries;
    std::vector<ActiveEdges> sweep_tree;
    std::vector<Index> retained_boundaries;
    std::vector<Index> hole_counts;
  };

  Index addVertex(const Vector &coordinates);
  void insertBox(const AABB &box, Index old_edge_count);
  void mergeVertices(Index old_vertex_count);
  void locateBoundaries();
  OverlayResult rebuildFaces(const AABB &box);

  Mesh m_mesh;
  std::optional<Index> m_exterior;
  std::vector<Vector> m_index_to_coordinates;
  std::unordered_map<Vector, Index> m_coordinates_to_index;
  // Top to bottom by y, then left to right by x.
  std::vector<Index> m_sorted_vertices;
  std::vector<Int> m_sweep_columns;
  OverlayWorkspace m_workspace;
};

} // namespace aoc::integer
