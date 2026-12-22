#include <charconv>
#include <cmath>
#include <flat_map>
#include <flat_set>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dijkstra.h"

template <typename T> constexpr std::string int_to_string(T v) {
  constexpr size_t bufsize = std::numeric_limits<T>::digits10 + 2;
  char buf[bufsize]{};
  const auto res = std::to_chars(buf, buf + bufsize, v);
  return std::string(buf, res.ptr);
}

struct Room {
  char name;
  std::vector<bool> mundane_map;
  std::vector<char> recursive_map;
  size_t w;
  size_t h;

  constexpr static std::optional<Room> parse(std::string_view &data) {
    if (!data.starts_with("Room"))
      return std::nullopt;

    char name = data[6];
    data.remove_prefix(11); // name line + 2 newlines

    auto nl = data.find_first_of('\n');
    auto width = nl;

    std::vector<char> rmap;
    while (nl == width) {
      for (size_t i = 0; i < width; i++) {
        rmap.push_back(data[i]);
      }
      data.remove_prefix(nl + 1);
      nl = data.find_first_of('\n');
    }
    data.remove_prefix(nl + 1);
    nl = data.find_first_of('\n');

    std::vector<bool> mmap;
    while (nl == width) {
      for (size_t i = 0; i < width; i++) {
        mmap.push_back(data[i] == '.');
      }
      data.remove_prefix(nl + 1);
      nl = data.find_first_of('\n');
    }
    data.remove_prefix(nl + 1);
    data.remove_prefix(nl + 1);

    auto h = rmap.size() / width;
    return Room{.name = name,
                .mundane_map = std::move(mmap),
                .recursive_map = std::move(rmap),
                .w = width,
                .h = h};
  }

  constexpr bool mundane_at(size_t r, size_t c) const {
    return mundane_map[r * w + c];
  }

  constexpr char recursive_at(size_t r, size_t c) const {
    return recursive_map[r * w + c];
  }

  constexpr std::string to_string() const {
    std::string res = "\nRoom \"";
    res += name;
    res += "\"\n\n";
    for (size_t r = 0; r < h; r++) {
      for (size_t c = 0; c < w; c++) {
        res += recursive_at(r, c);
      }
      res += "\n";
    }
    res += "\n";
    for (size_t r = 0; r < h; r++) {
      for (size_t c = 0; c < w; c++) {
        res += mundane_at(r, c) ? '.' : '#';
      }
      res += "\n";
    }
    res += "\n";
    return res;
  }
};

constexpr std::pair<char, std::flat_map<char, Room>>
parseRooms(std::string_view data) {
  std::flat_map<char, Room> rooms;
  char first_room = ' ';
  do {
    if (auto r = Room::parse(data)) {
      rooms[r->name] = *r;
      if (first_room == ' ')
        first_room = r->name;
    } else
      break;
  } while (true);
  return make_pair(first_room, rooms);
}

struct MundaneSolution {
  int64_t t2r;
  int64_t l2r;
  int64_t b2r;
  int64_t l2b;
  int64_t t2b;
  int64_t t2l;

  constexpr std::string to_string() const {
    std::string res;
    res += "t2r=" + int_to_string(t2r) + ", l2r=" + int_to_string(l2r) +
           ", b2r=" + int_to_string(b2r) + ", l2b=" + int_to_string(l2b) +
           ", t2b=" + int_to_string(t2b) + ", t2l=" + int_to_string(t2l);
    return res;
  }
};

constexpr std::vector<int64_t> distTransform(const Room &room, size_t seed_r,
                                             size_t seed_c) {
  std::vector<int64_t> dist(room.h * room.w, -1);
  dist[seed_r * room.w + seed_c] = 0;

  std::vector<std::pair<size_t, size_t>> frontier{{seed_r, seed_c}};
  std::vector<std::pair<size_t, size_t>> next_frontier;

  int64_t next_dist = 1;

  auto processNeighbor = [&](size_t r, size_t c) {
    auto &n_dist = dist[r * room.w + c];
    if (n_dist < 0 && room.mundane_at(r, c)) {
      n_dist = next_dist;
      next_frontier.push_back(std::make_pair(r, c));
    }
  };

  while (!frontier.empty()) {
    next_frontier.clear();
    while (!frontier.empty()) {
      auto loc = frontier.back();
      frontier.pop_back();

      if (loc.first > 0)
        processNeighbor(loc.first - 1, loc.second);
      if (loc.first < room.h - 1)
        processNeighbor(loc.first + 1, loc.second);
      if (loc.second > 0)
        processNeighbor(loc.first, loc.second - 1);
      if (loc.second < room.w - 1)
        processNeighbor(loc.first, loc.second + 1);
    }
    frontier.swap(next_frontier);
    next_dist++;
  }

  return dist;
}

constexpr MundaneSolution solveMundane(const Room &room) {
  auto dist_from_r = distTransform(room, room.h / 2, room.w - 1);
  auto dist_from_b = distTransform(room, room.h - 1, room.w / 2);
  auto dist_from_l = distTransform(room, room.h / 2, 0);
  return MundaneSolution{
      .t2r = dist_from_r[room.w / 2],
      .l2r = dist_from_r[(room.h / 2) * room.w],
      .b2r = dist_from_r[(room.h - 1) * room.w + room.w / 2],
      .l2b = dist_from_b[(room.h / 2) * room.w],
      .t2b = dist_from_b[room.w / 2],
      .t2l = dist_from_l[room.w / 2],
  };
}

constexpr MundaneSolution solveRecursiveBase(
    const Room &room,
    const std::flat_map<char, MundaneSolution> &mundane_solutions) {
  // We can view the recursive base case as a graph
  // Each room has 4 nodes:
  //     T
  //  L     R
  //     B
  // Nodes are optionally connected by edges if you can reach one from the
  // other and are weighted by the number of steps to do so. These edge weights
  // are the members of MundaneSolution.
  //
  // Then, each room adjacent room is connected (T/B, R/L, ...) by a weight of
  // 1.
  //
  // We need to find the shortest distance from each edge to another, so 3
  // invocations of Dijkstra's algorithm

  auto get_neighbors = [&](int v,
                           std::vector<std::pair<size_t, double>> &neighbors) {
    size_t room_part = v / 4;
    size_t room_r = room_part / room.w;
    size_t room_c = room_part % room.w;
    size_t node = v % 4;

    // Add room-internal edges
    auto mundane = mundane_solutions.at(room.recursive_at(room_r, room_c));
    if (node == 0) { // left
      if (mundane.t2l > 0)
        neighbors.emplace_back(v + 1, mundane.t2l);
      if (mundane.l2r > 0)
        neighbors.emplace_back(v + 2, mundane.l2r);
      if (mundane.l2b > 0)
        neighbors.emplace_back(v + 3, mundane.l2b);
    } else if (node == 1) { // Top
      if (mundane.t2l > 0)
        neighbors.emplace_back(v - 1, mundane.t2l);
      if (mundane.t2r > 0)
        neighbors.emplace_back(v + 1, mundane.t2r);
      if (mundane.t2b > 0)
        neighbors.emplace_back(v + 2, mundane.t2b);
    } else if (node == 2) { // Right
      if (mundane.l2r > 0)
        neighbors.emplace_back(v - 2, mundane.l2r);
      if (mundane.t2r > 0)
        neighbors.emplace_back(v - 1, mundane.t2r);
      if (mundane.b2r > 0)
        neighbors.emplace_back(v + 1, mundane.b2r);
    } else { // Bottom
      if (mundane.l2b > 0)
        neighbors.emplace_back(v - 3, mundane.l2b);
      if (mundane.t2b > 0)
        neighbors.emplace_back(v - 2, mundane.t2b);
      if (mundane.b2r > 0)
        neighbors.emplace_back(v - 1, mundane.b2r);
    }

    // Add between room edges
    if (node == 0) { // Left
      if (room_c > 0)
        neighbors.emplace_back(4 * (room_r * room.w + room_c - 1) + 2, 1);
    } else if (node == 1) { // Top
      if (room_r > 0)
        neighbors.emplace_back(4 * ((room_r - 1) * room.w + room_c) + 3, 1);
    } else if (node == 2) { // Right
      if (room_c < room.w - 1)
        neighbors.emplace_back(4 * (room_r * room.w + room_c + 1) + 0, 1);
    } else if (node == 3) { // Bottom
      if (room_r < room.h - 1)
        neighbors.emplace_back(4 * ((room_r + 1) * room.w + room_c) + 1, 1);
    }
  };

  // Nodes are index as 4 * room_idx + node_idx, node_idx: LTRB<->0123
  // room_idx is row-major
  auto from_right =
      dijkstra(4 * room.h * room.w,
               4 * ((room.h / 2) * room.w + room.w - 1) + 2, get_neighbors);
  auto from_bottom =
      dijkstra(4 * room.h * room.w,
               4 * ((room.h - 1) * room.w + room.w / 2) + 3, get_neighbors);
  auto from_left =
      dijkstra(4 * room.h * room.w, 4 * ((room.h / 2) * room.w), get_neighbors);

  auto i64 = [](double x) {
    if (x == std::numeric_limits<double>::infinity())
      return int64_t{-1};
    return static_cast<int64_t>(x + 0.5);
  };

  return MundaneSolution{
      .t2r = i64(from_right[4 * (room.w / 2) + 1]),
      .l2r = i64(from_right[4 * ((room.h / 2) * room.w)]),
      .b2r = i64(from_right[4 * ((room.h - 1) * room.w + room.w / 2) + 3]),
      .l2b = i64(from_bottom[4 * ((room.h / 2) * room.w)]),
      .t2b = i64(from_bottom[4 * (room.w / 2) + 1]),
      .t2l = i64(from_left[4 * (room.w / 2) + 1])};
}

constexpr std::string printRooms(const std::flat_map<char, Room> &rooms) {
  std::string res;
  for (const auto &[name, room] : rooms) {
    res += room.to_string();

    auto mundane_sol = solveMundane(room);
    res += mundane_sol.to_string() + "\n";
  }
  return res;
}

constexpr std::string
recursiveGraph(const Room &room,
               const std::flat_map<char, MundaneSolution> &base_solutions) {
  constexpr int room_spacing = 4;
  constexpr int side_offset = 1;

  std::string g = "\ndigraph \"G\" {\n";
  g += "  graph [layout=neato, overlap=false, splines=false];\n";
  g += "  edge [dir=none];\n";

  auto nodeName = [&](size_t r, size_t c, char side) {
    std::string s = "n";
    s += room.recursive_at(r, c);
    s += "_" + int_to_string(r) + "_" + int_to_string(c) + "_";
    s += side;
    return s;
  };

  auto nodePosition = [&](size_t r, size_t c, char side) {
    const int x = c * room_spacing;
    const int y = -r * room_spacing;

    switch (side) {
    case 'l':
      return std::pair{x - side_offset, y};
    case 't':
      return std::pair{x, y + side_offset};
    case 'r':
      return std::pair{x + side_offset, y};
    case 'b':
      return std::pair{x, y - side_offset};
    default:
      return std::pair{x, y};
    }
  };

  // Declare all room nodes at fixed positions.
  for (size_t r = 0; r < room.h; ++r) {
    for (size_t c = 0; c < room.w; ++c) {
      for (char side : {'l', 't', 'r', 'b'}) {
        const auto [x, y] = nodePosition(r, c, side);

        g += "  " + nodeName(r, c, side);
        g += " [shape=box, pos=\"";
        g += int_to_string(x) + "," + int_to_string(y);
        g += "!\"];\n";
      }
    }
  }

  // Make a cluster for each room.
  for (size_t r = 0; r < room.h; ++r) {
    for (size_t c = 0; c < room.w; ++c) {
      const auto id = room.recursive_at(r, c);
      const auto sol = base_solutions.at(id);

      g += "subgraph cluster_";
      g += id;
      g += int_to_string(r) + "_" + int_to_string(c);
      g += " {\n  color=blue;\n";

      for (char side : {'l', 't', 'r', 'b'}) {
        g += "  " + nodeName(r, c, side) + ";\n";
      }

      // Visible weighted edges inside the room.
      if (sol.t2r > 0) {
        g += "  " + nodeName(r, c, 't') + " -> " + nodeName(r, c, 'r') +
             " [label=\"" + int_to_string(sol.t2r) + "\"];\n";
      }

      if (sol.l2r > 0) {
        g += "  " + nodeName(r, c, 'l') + " -> " + nodeName(r, c, 'r') +
             " [label=\"" + int_to_string(sol.l2r) + "\"];\n";
      }

      if (sol.b2r > 0) {
        g += "  " + nodeName(r, c, 'r') + " -> " + nodeName(r, c, 'b') +
             " [label=\"" + int_to_string(sol.b2r) + "\"];\n";
      }

      if (sol.l2b > 0) {
        g += "  " + nodeName(r, c, 'l') + " -> " + nodeName(r, c, 'b') +
             " [label=\"" + int_to_string(sol.l2b) + "\"];\n";
      }

      if (sol.t2b > 0) {
        g += "  " + nodeName(r, c, 't') + " -> " + nodeName(r, c, 'b') +
             " [label=\"" + int_to_string(sol.t2b) + "\"];\n";
      }

      if (sol.t2l > 0) {
        g += "  " + nodeName(r, c, 't') + " -> " + nodeName(r, c, 'l') +
             " [label=\"" + int_to_string(sol.t2l) + "\"];\n";
      }

      g += "}\n";
    }
  }

  // Connect adjacent rooms.
  for (size_t r = 0; r < room.h; ++r) {
    for (size_t c = 0; c < room.w; ++c) {
      if (r > 0) {
        g += nodeName(r - 1, c, 'b') + " -> " + nodeName(r, c, 't') +
             " [label=\"1\"];\n";
      }

      if (c > 0) {
        g += nodeName(r, c - 1, 'r') + " -> " + nodeName(r, c, 'l') +
             " [label=\"1\"];\n";
      }
    }
  }

  g += "}\n";
  return g;
}

constexpr std::string getAnswer(std::string_view input_data, int n_recursive) {
  auto [first_room, rooms] = parseRooms(input_data);

  std::string debug = "\nMundane:\n";

  std::flat_map<char, MundaneSolution> current_solutions, next_solutions;
  for (const auto &[id, room] : rooms) {
    current_solutions[id] = solveMundane(room);
    debug += id;
    debug += ": " + current_solutions[id].to_string() + "\n";
  }
  debug += "\n";
  // return debug;

  for (int i = 0; i < n_recursive; i++) {
    debug += "Recursive " + int_to_string(i) + ":\n";
    for (const auto &[id, room] : rooms) {
      next_solutions[id] = solveRecursiveBase(room, current_solutions);
      debug += id;
      debug += ": " + next_solutions[id].to_string() + "\n";
    }
    debug += "\n";
    std::swap(current_solutions, next_solutions);
    next_solutions.clear();
  }

  // return recursiveGraph(rooms.at(first_room), current_solutions);
  auto res = solveRecursiveBase(rooms.at('T'), current_solutions);

  debug += "\nFinal:\n" + res.to_string();
  return debug;
  return int_to_string(res.l2r);
}

constexpr char data[] = {
// #embed "sample.txt"
#embed "input.txt"
};
constexpr std::string_view input_data{data, sizeof(data)};

// OBSERVATION: The exits of the recursive room also seems to be in the middle
// of the rows/columns, so we could probably just treat the recursive room like
// the mundane room. The difference is we now need a graph and have to do
// dijkstra's algorithm from the exit nodes.
// static_assert(false, printRooms(parseRooms(input_data).second));
// static_assert(false, recursiveBaseGraph(parseRooms(input_data)));
static_assert(false, getAnswer(input_data, 8));
