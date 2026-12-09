#include <integer_aabb_plannar_arrangement.hpp>

#include <boost/multiprecision/cpp_int.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <numeric>
#include <span>
#include <stdexcept>

namespace aoc::integer {

namespace {

constexpr Index east = 0;
constexpr Index north = 1;
constexpr Index south = 3;

bool isInsideBox(const AABB &box, const Vector &corner) {
  return box.xmin() <= corner.x and corner.x < box.xmax() and
         box.ymin() <= corner.y and corner.y < box.ymax();
}

struct Segment {
  bool vertical;
  Int fixed;
  Int first;
  Int last;

  Vector point(const Int position) const {
    return vertical ? Vector{fixed, position} : Vector{position, fixed};
  }
};

Segment makeSegment(const Vector &start, const Vector &end) {
  if (start.x == end.x) {
    return {true, start.x, start.y, end.y};
  }
  return {false, start.y, start.x, end.x};
}

std::span<Int> sortCuts(const std::span<Int> cuts) {
  std::ranges::sort(cuts);
  return cuts.first(std::ranges::unique(cuts).begin() - cuts.begin());
}

} // namespace

AABBPlannarArrangement::AABBPlannarArrangement() = default;

AABBPlannarArrangement::AABBPlannarArrangement(const AABB &box)
    : AABBPlannarArrangement{} {
  incorporate(box);
}

AABBPlannarArrangement::OverlayResult
AABBPlannarArrangement::incorporate(const AABB &box) {
  const auto old_vertex_count = m_mesh.vertices.size();
  const auto old_edge_count = m_mesh.edges.size();
  const auto old_face_count = m_mesh.faces.size();

  if (box.xmin() == box.xmax() or box.ymin() == box.ymax()) {
    return {};
  }

  m_workspace.split_origins.clear();
  const std::array columns{box.xmin(), box.xmax()};
  std::array<bool, columns.size()> added_columns{};
  try {
    for (Index i = 0; i < columns.size(); ++i) {
      const auto x = columns.at(i);
      const auto position = std::ranges::lower_bound(m_sweep_columns, x);
      if (position == m_sweep_columns.end() or *position != x) {
        m_sweep_columns.insert(position, x);
        added_columns.at(i) = true;
      }
    }
    insertBox(box, old_edge_count);
    if (m_mesh.edges.size() == old_edge_count) {
      return {};
    }
    mergeVertices(old_vertex_count);
    return rebuildFaces(box);
  } catch (...) {
    // Existing half-edges keep their links and faces until the final commit.
    for (const auto &[edge, origin] : m_workspace.split_origins) {
      m_mesh.edges.at(edge).origin = origin;
    }
    m_mesh.edges.resize(old_edge_count);
    m_mesh.vertices.resize(old_vertex_count);
    m_mesh.faces.resize(old_face_count);
    std::erase_if(m_sorted_vertices, [old_vertex_count](const Index vertex) {
      return vertex >= old_vertex_count;
    });
    while (m_index_to_coordinates.size() > old_vertex_count) {
      m_coordinates_to_index.erase(m_index_to_coordinates.back());
      m_index_to_coordinates.pop_back();
    }
    for (Index i = 0; i < columns.size(); ++i) {
      if (added_columns.at(i)) {
        m_sweep_columns.erase(
            std::ranges::lower_bound(m_sweep_columns, columns.at(i)));
      }
    }
    throw;
  }
}

Index AABBPlannarArrangement::addVertex(const Vector &coordinates) {
  const auto found = m_coordinates_to_index.find(coordinates);
  if (found != m_coordinates_to_index.end()) {
    return found->second;
  }

  const auto index = m_index_to_coordinates.size();
  m_index_to_coordinates.push_back(coordinates);
  m_mesh.vertices.emplace_back();
  m_workspace.outgoing.push_back({no_index, no_index, no_index, no_index});
  m_coordinates_to_index.emplace(coordinates, index);
  return index;
}

void AABBPlannarArrangement::insertBox(const AABB &box,
                                       const Index old_edge_count) {
  const std::array sides{
      makeSegment(box.bottomLeft(), box.bottomRight()),
      makeSegment(box.bottomRight(), box.topRight()),
      makeSegment(box.topLeft(), box.topRight()),
      makeSegment(box.bottomLeft(), box.topLeft()),
  };
  auto &box_cuts = m_workspace.box_cuts;
  for (Index i = 0; i < sides.size(); ++i) {
    const auto &side = sides.at(i);
    box_cuts.at(i).assign({side.first, side.last});
  }

  auto &outgoing = m_workspace.outgoing;
  outgoing.assign(m_mesh.vertices.size(),
                  {no_index, no_index, no_index, no_index});
  auto &edges = m_mesh.edges;
  const auto connect = [&outgoing](const Index from, const Index to,
                                   const Index direction, const Index edge) {
    outgoing.at(from).at(direction) = edge;
    outgoing.at(to).at(direction + 2) = edge + 1;
  };
  const auto append_edge = [&edges, &connect](const Index from, const Index to,
                                              const Index direction,
                                              const Index left_face,
                                              const Index right_face) {
    const auto edge = edges.size();
    edges.push_back(Edge{.origin = from,
                         .twin = edge + 1,
                         .prev = 0,
                         .next = 0,
                         .incident_face = left_face});
    edges.push_back(Edge{.origin = to,
                         .twin = edge,
                         .prev = 0,
                         .next = 0,
                         .incident_face = right_face});
    connect(from, to, direction, edge);
  };

  // Twin pairs are consecutive, with the first half-edge going east or north.
  // Keep the original pair for the first piece and append any additional
  // pieces.
  for (Index edge = 0; edge < old_edge_count; edge += 2) {
    const auto from = edges.at(edge).origin;
    const auto to = edges.at(edge + 1).origin;
    const auto segment = makeSegment(m_index_to_coordinates.at(from),
                                     m_index_to_coordinates.at(to));
    const auto direction = segment.vertical ? north : east;
    std::array<Int, 8> cuts{};
    Index cut_count = 0;
    for (Index i = 0; i < sides.size(); ++i) {
      const auto &side = sides.at(i);
      if (segment.vertical == side.vertical) {
        if (segment.fixed != side.fixed) {
          continue;
        }
        const auto first = std::max(segment.first, side.first);
        const auto last = std::min(segment.last, side.last);
        if (first > last) {
          continue;
        }
        box_cuts.at(i).insert(box_cuts.at(i).end(), {first, last});
        for (const auto cut : {first, last}) {
          if (segment.first < cut and cut < segment.last) {
            cuts.at(cut_count++) = cut;
          }
        }
      } else if (segment.first <= side.fixed and side.fixed <= segment.last and
                 side.first <= segment.fixed and segment.fixed <= side.last) {
        box_cuts.at(i).push_back(segment.fixed);
        if (segment.first < side.fixed and side.fixed < segment.last) {
          cuts.at(cut_count++) = side.fixed;
        }
      }
    }
    if (cut_count == 0) {
      connect(from, to, direction, edge);
      continue;
    }

    const auto split_points = sortCuts(std::span{cuts}.first(cut_count));
    const auto left_face = edges.at(edge).incident_face;
    const auto right_face = edges.at(edge + 1).incident_face;
    auto previous = addVertex(segment.point(split_points.front()));
    m_workspace.split_origins.emplace_back(edge + 1, to);
    edges.at(edge + 1).origin = previous;
    connect(from, previous, direction, edge);
    for (const auto cut : split_points.subspan(1)) {
      const auto vertex = addVertex(segment.point(cut));
      append_edge(previous, vertex, direction, left_face, right_face);
      previous = vertex;
    }
    append_edge(previous, to, direction, left_face, right_face);
  }

  for (Index i = 0; i < sides.size(); ++i) {
    const auto &side = sides.at(i);
    const auto direction = side.vertical ? north : east;
    const auto cuts = sortCuts(box_cuts.at(i));
    auto from = addVertex(side.point(cuts.front()));
    for (const auto cut : cuts.subspan(1)) {
      const auto to = addVertex(side.point(cut));
      if (outgoing.at(from).at(direction) == no_index) {
        append_edge(from, to, direction, no_index, no_index);
      }
      from = to;
    }
  }
}

void AABBPlannarArrangement::mergeVertices(const Index old_vertex_count) {
  const auto vertex_count = m_mesh.vertices.size();
  if (old_vertex_count == vertex_count) {
    return;
  }
  auto &new_vertices = m_workspace.new_vertices;
  new_vertices.resize(vertex_count - old_vertex_count);
  std::iota(new_vertices.begin(), new_vertices.end(), old_vertex_count);
  const auto precedes = [this](const Index lhs, const Index rhs) {
    const auto &a = m_index_to_coordinates.at(lhs);
    const auto &b = m_index_to_coordinates.at(rhs);
    return a.y == b.y ? a.x < b.x : a.y > b.y;
  };
  std::ranges::sort(new_vertices, precedes);

  m_sorted_vertices.resize(vertex_count);
  auto old_end = old_vertex_count;
  auto new_end = new_vertices.size();
  auto output = vertex_count;
  while (new_end != 0) {
    const auto next = new_vertices.at(new_end - 1);
    if (old_end != 0 and precedes(next, m_sorted_vertices.at(old_end - 1))) {
      m_sorted_vertices.at(--output) = m_sorted_vertices.at(--old_end);
    } else {
      m_sorted_vertices.at(--output) = next;
      --new_end;
    }
  }
}

void AABBPlannarArrangement::locateBoundaries() {
  auto &workspace = m_workspace;
  auto &tree = workspace.sweep_tree;
  const auto leaf = std::bit_ceil(m_sweep_columns.size());
  tree.assign(2 * leaf, ActiveEdges{});

  // The rightmost nonempty node in a prefix gives the nearest edge to the left.
  const auto nearest = [&tree, leaf](const Index columns,
                                     const Index ActiveEdges::*member) {
    if (columns == leaf) {
      return tree.at(1).*member;
    }
    for (auto end = leaf + columns; end > 1; end /= 2) {
      if (end % 2 != 0) {
        const auto edge = tree.at(end - 1).*member;
        if (edge != no_index) {
          return edge;
        }
      }
    }
    return no_index;
  };
  const auto update = [&tree, leaf](const Index column,
                                    const ActiveEdges active) {
    auto node = leaf + column;
    tree.at(node) = active;
    while (node > 1) {
      node /= 2;
      const auto &left = tree.at(2 * node);
      const auto &right = tree.at(2 * node + 1);
      const auto edge = right.edge != no_index ? right.edge : left.edge;
      const auto old_edge =
          right.old_edge != no_index ? right.old_edge : left.old_edge;
      auto &parent = tree.at(node);
      if (parent.edge == edge and parent.old_edge == old_edge) {
        break;
      }
      parent = {edge, old_edge};
    }
  };

  // Queries sample y + 1/2, so answer the entire row before activating edges
  // below it. Outer and inner corners sample x + 1/2 and x - 1/2 respectively.
  for (Index first = 0; first < m_sorted_vertices.size();) {
    const auto first_vertex = m_sorted_vertices.at(first);
    const auto y = m_index_to_coordinates.at(first_vertex).y;
    auto last = first;
    for (; last < m_sorted_vertices.size(); ++last) {
      const auto vertex = m_sorted_vertices.at(last);
      const auto &point = m_index_to_coordinates.at(vertex);
      if (point.y != y) {
        break;
      }
      const auto &outgoing = workspace.outgoing.at(vertex);
      for (const auto direction : {east, north}) {
        const auto corner = outgoing.at(direction);
        if (corner == no_index) {
          continue;
        }
        auto &boundary =
            workspace.boundaries.at(workspace.edge_boundaries.at(corner));
        if (boundary.corner != corner) {
          continue;
        }
        const auto column = std::ranges::lower_bound(m_sweep_columns, point.x) -
                            m_sweep_columns.begin();
        if (direction == east) {
          const auto hit = nearest(column + 1, &ActiveEdges::old_edge);
          if (hit != no_index) {
            boundary.related = m_mesh.edges.at(hit).incident_face;
          }
        } else {
          const auto hit = nearest(column, &ActiveEdges::edge);
          if (hit != no_index) {
            boundary.related = workspace.edge_boundaries.at(hit);
          }
        }
      }
    }
    for (; first < last; ++first) {
      const auto vertex = m_sorted_vertices.at(first);
      const auto &outgoing = workspace.outgoing.at(vertex);
      const auto edge = outgoing.at(south);
      if (edge == no_index and outgoing.at(north) == no_index) {
        continue;
      }
      const auto x = m_index_to_coordinates.at(vertex).x;
      const auto column = std::ranges::lower_bound(m_sweep_columns, x) -
                          m_sweep_columns.begin();
      const auto old =
          edge != no_index and m_mesh.edges.at(edge).incident_face != no_index;
      update(column, ActiveEdges{edge, old ? edge : no_index});
    }
  }
}

AABBPlannarArrangement::OverlayResult
AABBPlannarArrangement::rebuildFaces(const AABB &box) {
  auto &workspace = m_workspace;
  auto &edges = m_mesh.edges;
  workspace.next_edges.resize(edges.size());

  // Take the first edge clockwise from the twin to keep the face on the left.
  for (const auto &outgoing : workspace.outgoing) {
    const auto last =
        *std::find_if(outgoing.rbegin(), outgoing.rend(),
                      [](const Index edge) { return edge != no_index; });
    auto previous = last;
    for (const auto edge : outgoing) {
      if (edge != no_index) {
        workspace.next_edges.at(edges.at(edge).twin) = previous;
        previous = edge;
      }
    }
  }

  const auto origin = [this, &edges](const Index edge) -> const Vector & {
    return m_index_to_coordinates.at(edges.at(edge).origin);
  };
  auto &boundaries = workspace.boundaries;
  auto &edge_boundaries = workspace.edge_boundaries;
  boundaries.clear();
  edge_boundaries.assign(edges.size(), no_index);
  Index bounded_count = 0;
  for (Index edge = 0; edge < edges.size(); ++edge) {
    if (edge_boundaries.at(edge) != no_index) {
      continue;
    }
    auto corner = edge;
    auto current = edge;
    do {
      edge_boundaries.at(current) = boundaries.size();
      const auto &point = origin(current);
      const auto &leftmost = origin(corner);
      if (std::pair{point.x, point.y} < std::pair{leftmost.x, leftmost.y}) {
        corner = current;
      }
      current = workspace.next_edges.at(current);
    } while (current != edge);

    // At the lowest vertex on the leftmost side, an eastward departure
    // puts the face inside the boundary. A northward one puts it outside.
    const auto outer =
        origin(workspace.next_edges.at(corner)).x > origin(corner).x;
    boundaries.push_back(Boundary{.corner = corner, .outer = outer});
    bounded_count += outer;
  }

  locateBoundaries();

  const auto old_face_count = m_mesh.faces.size();
  const auto old_exterior = m_exterior.value_or(no_index);
  auto &retained = workspace.retained_boundaries;
  retained.assign(old_face_count, no_index);
  for (Index i = 0; i < boundaries.size(); ++i) {
    auto &boundary = boundaries.at(i);
    if (not boundary.outer) {
      continue;
    }
    boundary.inside_box = isInsideBox(box, origin(boundary.corner));
    if (boundary.related == no_index) {
      boundary.related = old_exterior;
    }
    const auto parent = boundary.related;
    if (parent == old_exterior) {
      continue;
    }
    auto &preferred = retained.at(parent);
    if (preferred == no_index or
        (boundaries.at(preferred).inside_box and not boundary.inside_box)) {
      preferred = i;
    }
  }

  OverlayResult result;
  const auto new_count = bounded_count + (m_exterior ? 1 : 0) - old_face_count;
  if (new_count != 0) {
    result.reserve(new_count);
  }
  auto next_face = old_face_count;
  for (Index i = 0; i < boundaries.size(); ++i) {
    auto &boundary = boundaries.at(i);
    if (not boundary.outer) {
      continue;
    }
    const auto parent = boundary.related;
    if (parent != old_exterior and retained.at(parent) == i) {
      boundary.face = parent;
    } else {
      boundary.face = next_face++;
      const auto from_existing =
          parent == no_index ? std::nullopt : std::optional<Index>{parent};
      result.emplace(boundary.face,
                     NewFaceData{.from_existing = from_existing,
                                 .inside_box = boundary.inside_box});
    }
  }
  const auto exterior = m_exterior.value_or(next_face);
  const auto face_count = next_face + (m_exterior ? 0 : 1);
  auto &hole_counts = workspace.hole_counts;
  hole_counts.assign(face_count, 0);
  for (Index i = 0; i < boundaries.size(); ++i) {
    const auto &boundary = boundaries.at(i);
    if (boundary.outer) {
      continue;
    }

    // An inner boundary only links to a boundary strictly to its left.
    // Resolve each chain once and cache the containing face along the way.
    auto neighbor = i;
    while (neighbor != no_index and boundaries.at(neighbor).face == no_index) {
      neighbor = boundaries.at(neighbor).related;
    }
    const auto face =
        neighbor == no_index ? exterior : boundaries.at(neighbor).face;
    auto current = i;
    while (current != neighbor and boundaries.at(current).face == no_index) {
      auto &link = boundaries.at(current);
      link.face = face;
      current = link.related;
    }
    ++hole_counts.at(face);
  }

  // Reserve before changing any existing links or face contents so an
  // allocation failure can roll back just the splits and appended geometry.
  auto &faces = m_mesh.faces;
  faces.resize(face_count);
  for (Index face = 0; face < face_count; ++face) {
    auto &holes = faces.at(face).inner_components;
    const auto required = hole_counts.at(face);
    if (required > holes.capacity()) {
      holes.reserve(std::max(required, 2 * holes.capacity()));
    }
  }
  for (auto &face : faces) {
    face.outer_component.reset();
    face.inner_components.clear();
  }
  for (const auto &boundary : boundaries) {
    auto &face = faces.at(boundary.face);
    if (boundary.outer) {
      face.outer_component = boundary.corner;
    } else {
      face.inner_components.push_back(boundary.corner);
    }
  }
  for (Index edge = 0; edge < edges.size(); ++edge) {
    const auto next = workspace.next_edges.at(edge);
    edges.at(edge).next = next;
    edges.at(next).prev = edge;
    edges.at(edge).incident_face = boundaries.at(edge_boundaries.at(edge)).face;
    m_mesh.vertices.at(edges.at(edge).origin).incident_edge = edge;
  }
  m_exterior = exterior;
  return result;
}

const Mesh &AABBPlannarArrangement::mesh() const { return m_mesh; }

const std::unordered_map<Vector, Index> &
AABBPlannarArrangement::coordinates() const {
  return m_coordinates_to_index;
}

IndexMap<Int> AABBPlannarArrangement::areas() const {
  using boost::multiprecision::cpp_int;
  const auto signed_area = [this](const Index start) {
    auto area = cpp_int{0};
    auto edge = start;
    do {
      const auto &half_edge = m_mesh.edges.at(edge);
      const auto &from = m_index_to_coordinates.at(half_edge.origin);
      edge = half_edge.next;
      const auto &to = m_index_to_coordinates.at(m_mesh.edges.at(edge).origin);
      // On an axis-aligned boundary, the integral of x dy is the signed area.
      area += cpp_int{from.x} * (cpp_int{to.y} - from.y);
    } while (edge != start);
    return area;
  };

  IndexMap<Int> areas;
  for (Index index = 0; index < m_mesh.faces.size(); ++index) {
    const auto &face = m_mesh.faces.at(index);
    if (not face.outer_component) {
      continue;
    }

    auto area = signed_area(*face.outer_component);
    // Hole boundaries are clockwise, so their signed areas are negative.
    for (const auto hole : face.inner_components) {
      area += signed_area(hole);
    }
    if (area > std::numeric_limits<Int>::max()) {
      throw std::overflow_error("Face area exceeds the range of Int");
    }
    areas.emplace(index, area.convert_to<Int>());
  }
  return areas;
}

} // namespace aoc::integer
