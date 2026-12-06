#include <array>
#include <charconv>
#include <cmath>
#include <flat_map>
#include <flat_set>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <vector>

constexpr int intSqrt(int x) {
  for (int i = 0; i < x / 2; i++) {
    if (i * i == x)
      return i;
  }
  throw std::runtime_error("bad input");
}

constexpr std::array<double, 2> getAnswer(std::string_view data) {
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

  if (!graph.contains(1))
    throw std::runtime_error("doesn't have 1");
  if (!graph.contains(2))
    throw std::runtime_error("doesn't have 1");
  if (!graph.contains(3))
    throw std::runtime_error("doesn't have 1");
  if (!graph.contains(2026))
    throw std::runtime_error("doesn't have 2026");

  int size = intSqrt(graph.size());
  if (size % 2 != 1)
    throw std::runtime_error("even input");

  // Reconstruct the grid
  std::vector<std::vector<int>> grid;
  for (int i = 0; i < size; i++)
    grid.emplace_back(size, -1);

  // We need 4 key lights to solve the problem, 1, 2, 3 (to fit the xform) and
  // 2026 (to get the answer). This lambda places a light on the grid and looks
  // out for key points to let us stop once we have it.
  bool donePlacing = false;
  std::flat_map<int, std::array<int, 2>> keypoints;
  std::flat_set<int> placed;
  auto place = [&](int light, int r, int c) {
    grid[r][c] = light;
    placed.insert(light);
    if (light == 1 || light == 2 || light == 3 || light == 2026) {
      keypoints[light] = {c, r};
      donePlacing = keypoints.size() == 4;
    }
  };

  // Seed with a corner, it doesn't matter which one, we will have a transform
  // later to translate grid coords to actual coords.
  for (const auto &lightAndNeighbors : graph) {
    if (lightAndNeighbors.second.size() == 2) {
      place(lightAndNeighbors.first, 0, 0);
      auto it = lightAndNeighbors.second.begin();
      place(*it++, 0, 1);
      place(*it++, 1, 0);
      break;
    }
  }

  // Fill out the rest of the top/left edges, these are constrained by being
  // a neighbor of the previously placed cell and being a non-interior cell.
  for (int d = 2; d < size; d++) {
    for (auto neighbor : graph.at(grid[0][d - 1])) {
      if (graph.at(neighbor).size() < 4 && !placed.contains(neighbor)) {
        place(neighbor, 0, d);
        break;
      }
    }
    for (auto neighbor : graph.at(grid[d - 1][0])) {
      if (graph.at(neighbor).size() < 4 && !placed.contains(neighbor)) {
        place(neighbor, d, 0);
      }
    }
  }

  // Now, do the rest of the grid, traversing top-left to bottom right. The
  // cells are determined by being a common neighbor of the cell above and to
  // the left.
  for (int r = 1; r < size && !donePlacing; r++) {
    for (int c = 1; c < size && !donePlacing; c++) {
      const auto &aboveNeighbors = graph.at(grid[r - 1][c]);
      const auto &leftNeighbors = graph.at(grid[r][c - 1]);
      for (auto neighbor : aboveNeighbors) {
        if (leftNeighbors.contains(neighbor) && !placed.contains(neighbor)) {
          place(neighbor, r, c);
          break;
        }
      }
    }
  }

  if (!donePlacing) {
    throw std::runtime_error("unable to find all keypoints");
  }

  // [x1 y1 1][a d]   [X1 Y1]
  // [x2 y2 1][b e] = [X2 Y2]
  // [x3 y3 1][c f]   [X3 Y3]
  //
  // [a d]   [x1 y1 1]-1 [47 30]
  // [b e] = [x2 y2 1]   [29 59]
  // [c f]   [x3 y3 1]   [56 35]

  // A^-1 = 1/|A| * adj(A)
  // |A| = (x1y2 + y1x3 + x2y3) - (x1y3 + y1x2 - y2x3)

  // adj(A) = C^T
  //     [(y2 - y3)   -(x2 - x3)  (x2y3 - y2x3)]
  // C = [-(y1 - y3)  (x1 - x3)  -(x1y3 - y1x3)]
  //     [(y1 - y2)   -(x1 - x2)  (x1y2 - y1x2)]
  //
  //         1   [    (y2 - y3)     -(y1 - y3)      (y1 - y2)]
  // A^-1 = ---  [   -(x2 - x3)      (x1 - x3)     -(x1 - x2)]
  //        |A|  [(x2y3 - y2x3) -(x1y3 - y1x3)  (x1y2 - y1x2)]

  auto [x1, y1] = keypoints.at(1);
  auto [x2, y2] = keypoints.at(2);
  auto [x3, y3] = keypoints.at(3);
  double detA = (x1 * y2 + y1 * x3 + x2 * y3) - (x1 * y3 + y1 * x2 + y2 * x3);
  double s = 1.0 / detA;

  double Ainv[3][3] = {
      {s * (y2 - y3), -s * (y1 - y3), s * (y1 - y2)},  //
      {-s * (x2 - x3), s * (x1 - x3), -s * (x1 - x2)}, //
      {s * (x2 * y3 - y2 * x3), -s * (x1 * y3 - y1 * x3),
       s * (x1 * y2 - y1 * x2)} //
  };

  double params[3][2] = {
      {Ainv[0][0] * 47 + Ainv[0][1] * 29 + Ainv[0][2] * 56,
       Ainv[0][0] * 30 + Ainv[0][1] * 59 + Ainv[0][2] * 35},
      {Ainv[1][0] * 47 + Ainv[1][1] * 29 + Ainv[1][2] * 56,
       Ainv[1][0] * 30 + Ainv[1][1] * 59 + Ainv[1][2] * 35},
      {Ainv[2][0] * 47 + Ainv[2][1] * 29 + Ainv[2][2] * 56,
       Ainv[2][0] * 30 + Ainv[2][1] * 59 + Ainv[2][2] * 35},
  };

  auto [x2026, y2026] = keypoints.at(2026);
  double x = params[0][0] * x2026 + params[1][0] * y2026 + params[2][0];
  double y = params[0][1] * x2026 + params[1][1] * y2026 + params[2][1];

  return {x, y};
}

constexpr char data[] = {
#embed "input.txt"
};
constexpr std::string_view input_data{data, sizeof(data)};

constexpr auto answer = getAnswer(input_data);
constexpr std::array<double, 2> wrong{0, 0};
static_assert(answer[0] == 0);
static_assert(answer[1] == 0);
