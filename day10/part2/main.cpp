#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <flat_map>
#include <flat_set>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

#include "a_star.h"
#include "grid.h"

enum Contents : std::uint8_t {
  CRYSTAL = 0,
  SHELTER = 1,
  CLEAR = 2,
};

constexpr int UNREACHABLE = std::numeric_limits<int>::max();

template <typename T> constexpr std::string int_to_string(T v) {
  constexpr size_t bufsize = std::numeric_limits<T>::digits10 + 2;
  char buf[bufsize]{};
  const auto res = std::to_chars(buf, buf + bufsize, v);
  return std::string(buf, res.ptr);
}

class Map {
public:
  constexpr Map(Grid<uint8_t> map,
                std::vector<std::pair<int, int>> shelter_locs,
                std::vector<std::pair<int, int>> robot_locs)
      : map_(std::move(map)), shelter_locs_(std::move(shelter_locs)),
        robot_locs_(std::move(robot_locs)) {}

  constexpr std::uint8_t operator()(int r, int c) const { return map_(r, c); }

  constexpr static Map from_string(std::string_view data) {
    int width = 0;
    for (int i = 0; i < data.size(); i++) {
      if (data[i] == '\n') {
        width = i;
        break;
      }
    }

    std::vector<std::pair<int, int>> shelter_locs, robot_locs;
    auto map = std::unique_ptr<uint8_t[]>(new uint8_t[data.size()]);
    int idx = 0;
    for (int i = 0; i < data.size(); i++) {
      char c = data[i];
      if (c == '#')
        map[idx++] = CRYSTAL;
      else if (c == '.' || c == '@') {
        if (c == '@') {
          robot_locs.emplace_back(idx / width, idx % width);
        }
        map[idx++] = CLEAR;
      } else if (c == 'S') {
        shelter_locs.emplace_back(idx / width, idx % width);
        map[idx++] = SHELTER;
      }
    }
    auto height = idx / width;
    return Map(Grid(std::move(map), height, width), std::move(shelter_locs),
               std::move(robot_locs));
  }

  constexpr std::string to_string() const {
    std::string res = "\n";
    for (int r = 0; r < map_.h(); r++) {
      for (int c = 0; c < map_.w(); c++) {
        auto val = (*this)(r, c);
        if (val == CRYSTAL)
          res += "#";
        else if (val == SHELTER)
          res += "S";
        else if (val == CLEAR)
          res += ".";
      }
      res += "\n";
    }
    for (auto [r, c] : shelter_locs_)
      res[1 + r * (map_.w() + 1) + c] = 'S';
    for (auto [r, c] : robot_locs_)
      res[1 + r * (map_.w() + 1) + c] = '@';
    return res;
  }

  constexpr int width() const { return map_.w(); }
  constexpr int height() const { return map_.h(); }
  constexpr const std::vector<std::pair<int, int>> &shelter_locs() const {
    return shelter_locs_;
  }
  constexpr const std::vector<std::pair<int, int>> &robot_locs() const {
    return robot_locs_;
  }

  constexpr size_t num_robots() const { return robot_locs_.size(); }

private:
  Grid<std::uint8_t> map_;
  std::vector<std::pair<int, int>> shelter_locs_;
  std::vector<std::pair<int, int>> robot_locs_;
};

constexpr Grid<int> distFromShelter(const Map &map) {
  Grid<int> res(map.height(), map.width());
  res.fill(UNREACHABLE);

  std::vector<std::pair<int, int>> frontier;
  for (const auto &[r, c] : map.shelter_locs()) {
    frontier.emplace_back(r, c);
  }

  int dist = 0;
  auto h = map.height();
  auto w = map.width();
  std::vector<std::pair<int, int>> next_frontier;
  while (!frontier.empty()) {
    next_frontier.clear();
    for (const auto &loc : frontier) {
      if (res(loc.first, loc.second) < dist)
        continue;

      res(loc.first, loc.second) = dist;

      int up_r = loc.first - 1;
      int down_r = loc.first + 1;
      int left_c = loc.second - 1;
      int right_c = loc.second + 1;

      if (up_r >= 0 && map(up_r, loc.second) == CLEAR)
        next_frontier.emplace_back(up_r, loc.second);
      if (down_r < h && map(down_r, loc.second) == CLEAR)
        next_frontier.emplace_back(down_r, loc.second);
      if (left_c >= 0 && map(loc.first, left_c) == CLEAR)
        next_frontier.emplace_back(loc.first, left_c);
      if (right_c < w && map(loc.first, right_c) == CLEAR)
        next_frontier.emplace_back(loc.first, right_c);
    }

    std::swap(frontier, next_frontier);
    dist++;
  }

  return res;
}

// using State = std::array<int, 24>;

// Working around an Apple-clang bug in constexpr
// The State can't be trivially copyable
template <int N> struct State {
  std::array<uint64_t, (N + 3) / 4> data;

  constexpr State() { data.fill(0); }

  constexpr State &operator=(const State<N> &other) {
    for (size_t i = 0; i < data.size(); ++i) {
      data[i] = other.data[i];
    }
    return *this;
  }
  constexpr auto operator<=>(const State &) const = default;

  constexpr std::pair<uint8_t, uint8_t> get(size_t i) const {
    size_t idx = i / 4;
    size_t j = i % 4;
    auto val = (data[idx] >> (16 * j)) & uint64_t{65535};
    auto y = static_cast<uint8_t>(val & 255);
    auto x = static_cast<uint8_t>(val >> 8);
    return {y, x};
  }

  constexpr void set(size_t i, uint8_t y, uint8_t x) {
    size_t idx = i / 4;
    size_t j = i % 4;
    data[idx] = (data[idx] & ~(uint64_t{65535} << (16 * j))) |
                (((static_cast<uint64_t>(x) << 8) | y) << (16 * j));
  }
};

template <int N> constexpr std::vector<State<N>> solve(const Map &map) {
  auto dist = distFromShelter(map);

  if (map.num_robots() > N)
    throw std::runtime_error("raise N");

  State<N> start, goal; // Most # robots is 12
  for (size_t i = 0; i < map.num_robots(); i++) {
    const auto &robot = map.robot_locs()[i];
    start.set(i, robot.first, robot.second);
    const auto &shelter = map.shelter_locs()[i];
    goal.set(i, shelter.first, shelter.second);
  }

  auto heuristic = [&](const State<N> &state) {
    double d = 0;
    for (size_t i = 0; i < map.num_robots(); i++) {
      auto [y, x] = state.get(i);
      d = std::max(d, static_cast<double>(dist(y, x)));
    }
    return d;
  };

  auto get_neighbors = [&](const State<N> &state,
                           std::vector<State<N>> &neighbors) {
    // We can send a broadcast ULRD, a neighbor only exists if one robot can
    // move

    auto try_dir = [&](int dx, int dy) {
      bool any = false;
      State<N> s = state;

      for (size_t i = 0; i < map.num_robots(); i++) {
        auto [y0, x0] = s.get(i);
        auto y = y0 + dy;
        auto x = x0 + dx;

        if (dist(y, x) != UNREACHABLE) {
          s.set(i, y, x);
          any = true;
        }
      }

      if (any)
        neighbors.push_back(std::move(s));
    };

    try_dir(-1, 0);
    try_dir(0, -1);
    try_dir(1, 0);
    try_dir(0, 1);
  };

  auto edge_weight = [&](const State<N> &, const State<N> &) { return 1; };

  return aStar(start, goal, heuristic, get_neighbors, edge_weight);
}

constexpr std::vector<Map> parseInput(std::string_view input) {
  while (input.ends_with('\n'))
    input.remove_suffix(1);

  std::vector<Map> regions;
  while (!input.empty()) {
    auto pos = input.find("\n\n");
    regions.push_back(Map::from_string(input.substr(0, pos)));
    if (pos != std::string_view::npos) {
      input.remove_prefix(pos + 2);
    } else {
      input.remove_prefix(input.size());
    }
  }
  return regions;
}

constexpr std::string getAnswer(std::string_view input) {
  auto regions = parseInput(input);
  std::uint64_t prod = 1;
#if 1
  auto r = 4;
  auto result = solve<2>(regions[r]);

  std::string debug = "\n";
  debug += regions[r].to_string();
  for (int i = result.size() - 1; i >= 0; i--) {
    debug += "\n";
    for (int j = 0; j < regions[r].num_robots(); j++) {
      debug += int_to_string(result[i].get(j).first) + "," +
               int_to_string(result[i].get(j).second) + " ";
    }
    debug += "\n";
  }
  debug += int_to_string(result.size() - 1) + "\n";
  return debug;
#else
  for (const auto &region : regions) {
    auto region_result = solve(region);
    prod *= region_result.size() - 1;
  }
  return int_to_string(prod);
#endif
}

constexpr char data[] = {
// #embed "sample.txt"
#embed "input.txt"
};
constexpr std::string_view input_data{data, sizeof(data)};

// static_assert(false, getAnswer(input_data));

int main() {
  std::string input_data_s{input_data};
  std::cout << getAnswer(input_data_s) << std::endl;
  return 0;
}
