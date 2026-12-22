#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <flat_map>
#include <flat_set>
#include <limits>
#include <memory>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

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
  constexpr Map(std::unique_ptr<uint8_t[]> map, int height, int width,
                std::vector<std::pair<int, int>> shelter_locs,
                std::vector<std::pair<int, int>> robot_locs)
      : map_(std::move(map)), height_(height), width_(width),
        shelter_locs_(std::move(shelter_locs)),
        robot_locs_(std::move(robot_locs)) {}

  constexpr std::uint8_t operator()(int r, int c) const {
    return map_[r * width_ + c];
  }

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
    return Map(std::move(map), idx / width, width, std::move(shelter_locs),
               std::move(robot_locs));
  }

  constexpr std::string to_string() const {
    std::string res = "\n";
    for (int r = 0; r < height_; r++) {
      for (int c = 0; c < width_; c++) {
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
      res[1 + r * (width_ + 1) + c] = 'S';
    for (auto [r, c] : robot_locs_)
      res[1 + r * (width_ + 1) + c] = '@';
    return res;
  }

  constexpr int width() const { return width_; }
  constexpr int height() const { return height_; }
  constexpr const std::vector<std::pair<int, int>> &shelter_locs() const {
    return shelter_locs_;
  }
  constexpr const std::vector<std::pair<int, int>> &robot_locs() const {
    return robot_locs_;
  }

private:
  std::unique_ptr<std::uint8_t[]> map_;
  std::vector<std::pair<int, int>> shelter_locs_;
  std::vector<std::pair<int, int>> robot_locs_;
  int height_;
  int width_;
};

constexpr std::unique_ptr<int[]> distTransformFrom(const Map &map, int r,
                                                   int c) {
  auto w = map.width();
  auto h = map.height();
  auto n = w * h;
  auto res = std::unique_ptr<int[]>(new int[n]);
  for (int i = 0; i < n; i++)
    res[i] = UNREACHABLE;

  int dist = 0;
  std::vector<std::pair<int, int>> frontier{{r, c}};
  std::vector<std::pair<int, int>> next_frontier;
  while (!frontier.empty()) {
    next_frontier.clear();
    for (const auto &loc : frontier) {
      if (res[loc.first * w + loc.second] < dist)
        continue;
      res[loc.first * w + loc.second] = dist;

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

constexpr std::vector<std::unique_ptr<int[]>>
distTransformFromSources(const Map &map) {
  std::vector<std::unique_ptr<int[]>> res;
  for (auto [r, c] : map.shelter_locs()) {
    res.push_back(distTransformFrom(map, r, c));
  }
  return res;
}

constexpr std::string renderDistTransform(const Map &map,
                                          const std::unique_ptr<int[]> &dist) {
  auto s = map.to_string();
  auto w = map.width();
  for (int r = 0; r < map.height(); r++) {
    for (int c = 0; c < w; c++) {
      auto d = dist[r * w + c];
      if (d != UNREACHABLE)
        s[1 + r * (w + 1) + c] = '0' + static_cast<char>(d % 10);
    }
  }

  return s;
}

constexpr int solve(const Map &map) {
  auto distFromShelters = distTransformFromSources(map);
  auto w = map.width();

  // Get the options per robot
  std::vector<std::vector<std::pair<int, int>>> optionsPerRobot;
  for (int i = 0; i < map.robot_locs().size(); i++) {
    auto &opts = optionsPerRobot.emplace_back();
    auto [r, c] = map.robot_locs()[i];
    for (int j = 0; j < distFromShelters.size(); j++) {
      auto d = distFromShelters[j][r * w + c];
      if (d != UNREACHABLE) {
        opts.emplace_back(j, d);
      }
    }
  }

  for (const auto &o : optionsPerRobot) {
    if (o.size() != 1)
      throw std::runtime_error("need optimal search");
  }

  std::size_t tot = 0;
  for (const auto &o : optionsPerRobot) {
    tot += o[0].second;
  }

  return tot;
}

/*
constexpr auto kSample = "###################\n"
                         "#@#...#@....#@....#\n"
                         "#.#.#.#.###.#.#####\n"
                         "#...#.#.#.#.#.#...#\n"
                         "#.#####.#.#.#.#.#.#\n"
                         "#....S#...#S#...#S#\n"
                         "###################\n";

constexpr auto kSample2 = "#########################\n"
                          "#@..#.#@....#@..#.#@....#\n"
                          "#.###.#.#####.#.#.#####.#\n"
                          "#.....#.#...#.#.#.#.#...#\n"
                          "#####.#.#.###.###.#.#.###\n"
                          "#....S#....S#....S#....S#\n"
                          "#########################\n";

constexpr auto kSample3 = "#########################\n"
                          "#@..#...#@....#.#@......#\n"
                          "#.#.#.#.#.#####.#.#.#####\n"
                          "#.#...#.#.#.....#.#.....#\n"
                          "#.#######.#.###.#.#####.#\n"
                          "#...#...#.#...#.#.#...#.#\n"
                          "#.#.#.###.###.#.#.###.#.#\n"
                          "#.#....S#.....#S#...#..S#\n"
                          "#########################\n";
static_assert(false, int_to_string(solve(Map::from_string(kSample3))));
*/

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

constexpr std::uint64_t getAnswer(std::string_view input) {
  auto regions = parseInput(input);
  std::uint64_t prod = 1;
  for (const auto &region : regions) {
    auto region_result = solve(region);
    prod *= region_result;
  }
  return prod;
}

constexpr char data[] = {
#embed "input.txt"
};
constexpr std::string_view input_data{data, sizeof(data)};

static_assert(false, int_to_string(getAnswer(input_data)));
