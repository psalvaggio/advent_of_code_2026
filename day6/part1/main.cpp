#include <charconv>
#include <cmath>
#include <flat_map>
#include <flat_set>
#include <ranges>
#include <string_view>
#include <vector>

constexpr int intSqrt(int x) {
  for (int i = 0; i < x / 2; i++) {
    if (i * i == x)
      return i;
  }
  throw std::runtime_error("bad input");
}

constexpr int getAnswer(std::string_view data) {
  std::flat_map<int, std::flat_set<int>> graph;

  for (auto subrange : std::views::split(data, '\n')) {
    auto line = std::string_view{std::ranges::begin(subrange),
                                 std::ranges::end(subrange)};
    if (line.empty())
      continue;
    auto dash_pos = line.find_first_of('-');
    int src = 0;
    std::from_chars(line.data(), line.data() + dash_pos, src);
    for (auto dstSubrange : std::views::split(line.substr(dash_pos + 1), ',')) {
      auto dstStr = std::string_view{std::ranges::begin(dstSubrange),
                                     std::ranges::end(dstSubrange)};
      int dst = 0;
      std::from_chars(dstStr.data(), dstStr.data() + dstStr.size(), dst);
      graph[src].insert(dst);
      graph[dst].insert(src);
    }
  }

  int size = intSqrt(graph.size());
  if (size % 2 != 1)
    throw std::runtime_error("even input");

  // Map of light ID to minimum L1 distance to an edge, the center will have
  // a distance of (size / 2)
  std::flat_map<int, int> distFromEdge;

  // Seed with edge pixels
  std::flat_set<int> frontier;
  for (const auto &srcAndNeighbors : graph) {
    if (srcAndNeighbors.second.size() != 4) {
      distFromEdge[srcAndNeighbors.first] = 0;
      frontier.insert(srcAndNeighbors.first);
    }
  }

  // Traverse until all lights are added.
  int dist = 1;
  while (distFromEdge.size() != graph.size()) {
    std::flat_set<int> nextFrontier;
    for (auto light : frontier) {
      for (auto neighbor : graph.at(light)) {
        if (!distFromEdge.contains(neighbor)) {
          distFromEdge[neighbor] = dist;
          nextFrontier.insert(neighbor);
        }
      }
      dist++;
    }

    std::swap(frontier, nextFrontier);
    nextFrontier.clear();
  }

  int maxDist = -1;
  int maxId = -1;
  for (const auto &lightAndDist : distFromEdge) {
    if (lightAndDist.second > maxDist) {
      maxDist = lightAndDist.second;
      maxId = lightAndDist.first;
    }
  }

  return maxId;
}

constexpr char data[] = {
#embed "input.txt"
};
constexpr std::string_view input_data{data, sizeof(data)};

constexpr int answer = getAnswer(input_data);
static_assert(answer == 0);
