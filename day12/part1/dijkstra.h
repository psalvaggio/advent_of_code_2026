/** Constexpr implementation of Dijkstra's algorithm
 */

#include <flat_set>
#include <limits>
#include <vector>

template <typename GetNeighbors>
constexpr std::vector<double> dijkstra(size_t n_vertices, size_t source,
                                       GetNeighbors &&get_neighbors) {
  std::vector<double> dist(n_vertices, std::numeric_limits<double>::infinity());
  dist[source] = 0;

  std::flat_set<std::pair<double, size_t>> pqueue;
  pqueue.emplace(0, source);

  std::vector<std::pair<size_t, double>> neighbors;
  while (!pqueue.empty()) {
    auto it = pqueue.begin();
    auto [d, u] = *it;
    pqueue.erase(it);

    if (d > dist[u])
      continue;

    neighbors.clear();
    get_neighbors(u, neighbors);
    for (auto [v, ew] : neighbors) {
      double d_thru_neighbor = dist[u] + ew;
      if (d_thru_neighbor < dist[v]) {
        dist[v] = d_thru_neighbor;
        pqueue.emplace(dist[v], v);
      }
    }
  }

  return dist;
}
