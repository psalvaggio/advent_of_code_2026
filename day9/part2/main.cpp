#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <flat_map>
#include <flat_set>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

#include "elements.h"
#include "grid.h"
#include "int_to_string.h"

using Patch = std::vector<std::pair<std::pair<int, int>, std::uint8_t>>;
using BoardPatch = std::flat_map<std::pair<int, int>, std::uint8_t>;

constexpr Grid<uint8_t> parseGrid(std::string_view data) {
  int width;
  for (int i = 0; i < data.size(); i++) {
    if (data[i] == '\n') {
      width = i;
      break;
    }
  }

  Grid<uint8_t> g(width, width, static_cast<uint8_t>(OBSTRUCTION));
  for (int i = 0, pos = 0; i < data.size(); i++, pos++) {
    auto c = data[i];
    auto &dst = g(pos / width, pos % width);
    if (c == '.') {
      dst = VERTICAL | HORIZONTAL | DOWN_RIGHT | DOWN_LEFT | UP_RIGHT | UP_LEFT;
    } else if (c == '#') {
      dst = OBSTRUCTION;
    } else if (c == '|') {
      dst = VERTICAL;
    } else if (c == '-') {
      dst = HORIZONTAL;
    } else if (c == 'F') {
      dst = DOWN_RIGHT;
    } else if (c == '7') {
      dst = DOWN_LEFT;
    } else if (c == 'L') {
      dst = UP_RIGHT;
    } else if (c == 'J') {
      dst = UP_LEFT;
    } else {
      pos--;
    }
  }

  return g;
}

class Board {
public:
  constexpr Board(const Board &) = default;
  constexpr Board(Board &&) = default;
  constexpr Board &operator=(Board &&) = default;

  constexpr Board(std::string_view data)
      : board_(parseGrid(data)), loop_check_(board_.h(), board_.w(), 0),
        height_(board_.h()), width_(board_.w()) {
    // Nothing can point towards an obstruction (edges are obstructions)
    for (int i = 0; i < width_; i++) {
      board_(0, i) &= ~(VERTICAL | UP_LEFT | UP_RIGHT);
      board_(height_ - 1, i) &= ~(VERTICAL | DOWN_LEFT | DOWN_RIGHT);
    }
    for (int i = 0; i < height_; i++) {
      board_(i, 0) &= ~(HORIZONTAL | UP_LEFT | DOWN_LEFT);
      board_(i, width_ - 1) &= ~(HORIZONTAL | DOWN_RIGHT | UP_RIGHT);
    }
    for (int r = 0; r < height_; r++) {
      for (int c = 0; c < width_; c++) {
        if (board_(r, c) != OBSTRUCTION)
          continue;

        if (r > 0)
          board_(r - 1, c) &= ~kDownOptions;
        if (r < height_ - 1)
          board_(r + 1, c) &= ~kUpOptions;
        if (c > 0)
          board_(r, c - 1) &= ~kRightOptions;
        if (c < width_ - 1)
          board_(r, c + 1) &= ~kLeftOptions;
      }
    }
    // Corners will by construction be resolved here

    // Initialize the loop check, this will be a per-element attribute, with
    // the value being the ID of the loop that pipe belongs to. If a new pipe
    // is added (and it's not the last one) and both its neighbors have the same
    // loop check value, then we have an internal loop.
    loop_check_.fill(0);

    // We're going to go over each resolved pipe, propagating the loop index to
    // every connected neighbor until all resolved pipes have an index.
    std::vector<std::pair<int, int>> stack;
    for (int r = 0; r < height_; r++) {
      for (int c = 0; c < width_; c++) {
        // Skip any obstruction or pipe that has been propagated to already
        auto &self = board_(r, c);
        if (self == OBSTRUCTION || !isResolved(self) || loop_check_(r, c) != 0)
          continue;

        int idx = next_loop_++;
        stack.emplace_back(r, c);
        while (!stack.empty()) {
          auto [r0, c0] = stack.back();
          stack.pop_back();

          auto &lc = loop_check_(r0, c0);
          if (lc == idx)
            continue;

          lc = idx;
          auto v = board_(r0, c0);
          if (pointedUp(v) && isResolved(r0 - 1, c0))
            stack.emplace_back(r0 - 1, c0);
          if (pointedLeft(v) && isResolved(r0, c0 - 1))
            stack.emplace_back(r0, c0 - 1);
          if (pointedDown(v) && isResolved(r0 + 1, c0))
            stack.emplace_back(r0 + 1, c0);
          if (pointedRight(v) && isResolved(r0, c0 + 1))
            stack.emplace_back(r0, c0 + 1);
        }
      }
    }
    for (int r = 0; r < height_; r++) {
      for (int c = 0; c < width_; c++) {
        auto lc = loop_check_(r, c);
        if (lc != 0)
          loops_.insert(lc);
      }
    }
  }

  constexpr std::string to_string() const {
    std::string res(2 * (width_ + 1) * height_ + 1, '\n');
    int pos = 1;
    for (int r = 0; r < height_; r++) {
      for (int c = 0; c < width_; c++) {
        res[pos++] = to_char(board_(r, c));
      }
      res[pos++] = '\t';
      for (int c = 0; c < width_; c++) {
        res[pos++] = int_to_string(loop_check_(r, c) % 10)[0];
      }
      res[pos++] = '\n';
    }
    return res;
  }

  constexpr std::uint8_t &operator()(int r, int c) { return board_(r, c); }

  constexpr std::uint8_t operator()(int r, int c) const { return board_(r, c); }

  constexpr bool resolveCell(int r, int c, uint8_t val) {
    auto &b = board_(r, c);
    if ((b & val) == 0)
      return false;
    board_(r, c) = val;

    auto left = board_(r, c - 1);
    auto up = board_(r - 1, c);
    auto right = board_(r, c + 1);
    auto down = board_(r + 1, c);

    // Fail if this would result in a pointing conflict
    if (selfUpDownLeftRightHasConflict(val, up, down, left, right))
      return false;

    // Update the loop check
    std::array<int, 2> neighbors{0, 0};
    int n = 0;
    if (pointedUp(val) && isResolved(up) && up != OBSTRUCTION)
      neighbors[n++] = loop_check_(r - 1, c);
    if (pointedLeft(val) && isResolved(left) && left != OBSTRUCTION)
      neighbors[n++] = loop_check_(r, c - 1);
    if (pointedDown(val) && isResolved(down) && down != OBSTRUCTION)
      neighbors[n++] = loop_check_(r + 1, c);
    if (pointedRight(val) && isResolved(right) && right != OBSTRUCTION)
      neighbors[n++] = loop_check_(r, c + 1);

    if (n == 0) {
      loop_check_(r, c) = next_loop_++;
    } else if (n == 1) {
      loop_check_(r, c) = neighbors[0];
    } else if (neighbors[0] == neighbors[1]) {
      if (neighbors[0] != 1)
        return false;
      bool all_resolved = true;
      bool any_non01 = false;
      for (int r = 0; r < height_; r++) {
        for (int c = 0; c < width_; c++) {
          if (!isResolved(r, c)) {
            all_resolved = false;
            break;
          }
          auto lc = loop_check_(r, c);
          if (lc != 1 && lc != 0) {
            any_non01 = true;
            break;
          }
        }
        if (!all_resolved || any_non01)
          break;
      }
      if (!all_resolved || any_non01)
        return false;
      loop_check_(r, c) = neighbors[0];
    } else {
      auto min_lc = std::min(neighbors[0], neighbors[1]);
      auto max_lc = std::max(neighbors[0], neighbors[1]);
      loop_check_(r, c) = min_lc;
      for (int r = 0; r < height_; r++) {
        for (int c = 0; c < width_; c++) {
          auto &lc = loop_check_(r, c);
          if (lc == max_lc)
            lc = min_lc;
        }
      }
    }

    return deduce();
  }

  constexpr bool deduce() {
    int n = width_ * height_;
    int deduced;

    do {
      deduced = 0;

      for (int r = 0; r < height_; r++) {
        for (int c = 0; c < width_; c++) {
          auto &self = board_(r, c);
          if (isResolved(self))
            continue;

          auto orig = self;
          auto up = board_(r - 1, c);
          auto down = board_(r + 1, c);
          auto left = board_(r, c - 1);
          auto right = board_(r, c + 1);

          // For each neighbor, if it points toward us, we have to point back
          // and if it doesn't point toward us, we can't point back.
          if (pointedDown(up)) {
            self &= (VERTICAL | UP_LEFT | UP_RIGHT);
          } else if (!couldPointDown(up)) {
            self &= (HORIZONTAL | DOWN_LEFT | DOWN_RIGHT);
          }
          if (pointedUp(down)) {
            self &= (VERTICAL | DOWN_LEFT | DOWN_RIGHT);
          } else if (!couldPointUp(down)) {
            self &= (HORIZONTAL | UP_LEFT | UP_RIGHT);
          }
          if (pointedRight(left)) {
            self &= (HORIZONTAL | DOWN_LEFT | UP_LEFT);
          } else if (!couldPointRight(left)) {
            self &= (VERTICAL | UP_RIGHT | DOWN_RIGHT);
          }
          if (pointedLeft(right)) {
            self &= (HORIZONTAL | DOWN_RIGHT | UP_RIGHT);
          } else if (!couldPointLeft(right)) {
            self &= (VERTICAL | UP_LEFT | DOWN_LEFT);
          }

          if (self == 0)
            return false; // conflict!

          if (self != orig) {
            deduced++;
            if (isResolved(self) && !resolveCell(r, c, self))
              return false;
          }
        }
      }
    } while (deduced > 0);

    return true;
  }

  constexpr std::string solve(std::string &debug) {
    debug += "Initial:\n" + to_string();
    deduce();
    debug += "\nFirst Deduce:\n" + to_string();

    // We're gonna do a backtracking algorithm. Start by capturing our solution
    // space by finding all options for all unresolved cells.
    std::vector<std::pair<int, int>> unresolved;
    std::vector<std::vector<Element>> possibilities;
    auto computeUnresolved = [&, this]() {
      unresolved.clear();
      possibilities.clear();
      for (int r = 0; r < height_; r++) {
        for (int c = 0; c < width_; c++) {
          if (isResolved(r, c))
            continue;

          auto e = board_(r, c);
          unresolved.emplace_back(r, c);
          auto &ps = possibilities.emplace_back();
          for (auto opt : kOptions) {
            if ((e & opt) != 0) {
              ps.push_back(opt);
            }
          }
        }
      }
    };

    // Firing off the backtracking right away was too much compute for
    // constexpr, so we're gonna prune the solution space a bit here. Look for
    // parts of the solution space that are totally unviable and deduce from
    // there to trim down the unresolved space. We're essentially trying all
    // length patches and seeing if they result in a conflict, then eliminating
    // those possibilities.
    int n_eliminated = 1;
    while (n_eliminated > 0) {
      n_eliminated = 0;
      computeUnresolved();

      debug += "\nUnresolved (" + int_to_string(unresolved.size()) + "):\n";
      for (size_t i = 0; i < unresolved.size(); i++) {
        debug += "(" + int_to_string(unresolved[i].first) + "," +
                 int_to_string(unresolved[i].second) +
                 "): " + int_to_string(possibilities[i].size()) + " options\n";
      }

      for (size_t i = 0; i < unresolved.size(); i++) {
        int n_viable = 0;
        int viable_idx = 0;
        for (size_t j = 0; j < possibilities[i].size(); j++) {
          Board b(*this);
          if (b.resolveCell(unresolved[i].first, unresolved[i].second,
                            possibilities[i][j])) {
            n_viable++;
            if (n_viable > 1)
              break;
            viable_idx = j;
          }
        }
        if (n_viable == 1) {
          debug += "\n(" + int_to_string(unresolved[i].first) + "," +
                   int_to_string(unresolved[i].second) +
                   "): only had one option ";
          debug += to_char(possibilities[i][viable_idx]);

          if (!resolveCell(unresolved[i].first, unresolved[i].second,
                           possibilities[i][viable_idx]))
            throw std::logic_error("");

          debug += "\n" + to_string();
          n_eliminated++;
          break;
        }
      }
    }
    if (unresolved.empty())
      return "Solved in initial loop:\n" + to_string();

    // Now go full backtracking.
    std::vector<Patch> stack;

    // Seed with all possibilities on the first unresolved one
    for (auto p : possibilities[0]) {
      auto &patch = stack.emplace_back();
      patch.emplace_back(unresolved[0], p);
    }

    while (!stack.empty()) {
      // Get the current patch and test it
      auto current = std::move(stack.back());
      stack.pop_back();

      bool viable = true;
      Board b(*this);
      for (const auto &[loc, val] : current) {
        if (!b.resolveCell(loc.first, loc.second, val)) {
          viable = false;
          break;
        }
      }

      // If this it wasn't viable, move on
      if (!viable)
        continue;

      // If it worked and was a full size solution, we're done
      auto patch_size = current.size();
      if (patch_size == unresolved.size()) {
        *this = std::move(b);
        return to_string();
      }

      // Otherwise, we're on a viable branch, so keep adding onto the stack
      for (auto opt : possibilities[patch_size]) {
        auto next = current;
        next.emplace_back(unresolved[patch_size], opt);
        stack.push_back(std::move(next));
      }
    }

    return "unable to solve";
    // throw std::runtime_error("unable to solve");
  }

  constexpr bool isResolved(std::uint8_t element) const {
    return element == OBSTRUCTION || element == HORIZONTAL ||
           element == VERTICAL || element == DOWN_RIGHT ||
           element == DOWN_LEFT || element == UP_RIGHT || element == UP_LEFT;
  }

  constexpr bool isResolved(int r, int c) const {
    return isResolved(board_(r, c));
  }

  constexpr int width() const { return width_; }
  constexpr int height() const { return height_; }

  constexpr std::size_t cost() const {
    std::size_t cost = 0;
    for (int r = 0; r < height_; r++) {
      for (int c = 0; c < width_; c++) {
        if (!isResolved(r, c))
          continue;
        cost += (1 + r + 1000 * c) * base_cost((*this)(r, c));
      }
    }
    return cost;
  }

private:
  Grid<uint8_t> board_;
  Grid<int> loop_check_;
  std::flat_set<int> loops_;
  int height_;
  int width_;
  std::uint8_t dummyObstruction = OBSTRUCTION;
  int next_loop_ = 1;
};

// constexpr std::size_t getAnswer(std::string_view input) {
constexpr std::string getAnswer(std::string_view input) {
  Board board(input);
  std::string s;
  board.solve(s);
  // return s;
  // return board.to_string();
  // board.solve();
  return int_to_string(board.cost());
}

constexpr char data[] = {
#embed "input.txt"
    // #embed "sample.txt"
    // #embed "sample2.txt"
};
constexpr std::string_view input_data{data, sizeof(data)};

static_assert(false, getAnswer(input_data));
