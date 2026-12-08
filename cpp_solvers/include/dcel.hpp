#pragma once

#include <functional>
#include <optional>
#include <unordered_map>
#include <vector>

namespace aoc::dcel {

using Index = std::size_t;

struct Vertex {
  Index incident_edge;
};

struct Edge {
  Index origin;
  Index twin;
  Index prev;
  Index next;
  Index incident_face;
};

struct Face {
  std::optional<Index> outer_component;
  std::vector<Index> inner_components;
};

struct Mesh {
  std::vector<Vertex> vertices;
  std::vector<Edge> edges;
  std::vector<Face> faces;
};

struct NewFaceData {
  std::optional<Index> from_existing;
  std::optional<Index> from_new;
};

template <typename Data> using IndexMap = std::unordered_map<Index, Data>;

using OverlayResult = IndexMap<NewFaceData>;

using IndexComparator = std::function<bool(const Index &, const Index &)>;

} // namespace aoc::dcel
