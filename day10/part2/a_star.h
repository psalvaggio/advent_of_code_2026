#pragma once

#include <algorithm>
#include <flat_map>
#include <flat_set>
#include <limits>
#include <vector>

template <typename K, typename V>
constexpr const V &get_or(const std::flat_map<K, V> &map, const K &key,
                          const V &default_val) {
  auto it = map.find(key);
  return (it != map.end()) ? it->second : default_val;
}

template <typename T>
constexpr inline std::vector<T>
reconstructPath(const std::flat_map<T, T> &came_from, const T &current) {
  std::vector<T> total_path{current};
  const T *cur = &current;
  while (true) {
    auto it = came_from.find(*cur);
    if (it == came_from.end())
      break;
    cur = &(it->second);
    total_path.push_back(*cur);
  }
  return total_path;
}

template <typename T, typename Heuristic, typename GetNeighbors,
          typename EdgeWeight>
constexpr std::vector<T> aStar(const T &start, const T &goal, Heuristic &&h,
                               GetNeighbors &&get_neighbors,
                               EdgeWeight &&edge_weight) {
  // Priority queue of heuristic value + node
  std::flat_set<std::pair<double, T>> open_set;
  open_set.emplace(h(start), start);

  // Node to node before it on cheapest path
  std::flat_map<T, T> came_from;

  // For each node n, g_score[n] is the cost of the cheapest path from start to
  // n currently known.
  constexpr auto kInf = std::numeric_limits<double>::infinity();
  std::flat_map<T, double> g_score;
  g_score[start] = 0;

  // For each node n, f_score[n] = gScore[n] + h(n). f_score[n] represents our
  // current best guess
  std::flat_map<T, double> f_score;
  f_score[start] = h(start);

  std::vector<T> neighbors;

  while (!open_set.empty()) {
    auto [dist, v] = *(open_set.begin());
    open_set.erase(open_set.begin());

    if (v == goal)
      return reconstructPath(came_from, v);

    auto cur_g = get_or(g_score, v, kInf);

    neighbors.clear();
    get_neighbors(v, neighbors);
    for (const auto &n : neighbors) {
      auto tentative_g_score = cur_g + edge_weight(v, n);
      if (tentative_g_score < get_or(g_score, n, kInf)) {
        came_from[n] = v;
        g_score[n] = tentative_g_score;
        f_score[n] = tentative_g_score + h(n);

        auto it = open_set.begin();
        for (; it != open_set.end(); ++it) {
          if (it->second == n) {
            break;
          }
        }

        bool found = it != open_set.end();
        if (found) {
          open_set.erase(it);
        }
        open_set.emplace(f_score[n], n);
      }
    }
  }

  throw std::runtime_error("unable to solve");
}
