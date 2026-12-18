#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <flat_map>
#include <flat_set>
#include <optional>
#include <ranges>
#include <string_view>
#include <variant>
#include <vector>

enum Element : std::uint8_t {
  OBSTRUCTION = 1,
  VERTICAL = 2,
  HORIZONTAL = 4,
  DOWN_RIGHT = 8,
  DOWN_LEFT = 16,
  UP_RIGHT = 32,
  UP_LEFT = 64,
};

constexpr std::size_t base_cost(std::uint8_t e) {
  if (e == VERTICAL)
    return 2;
  if (e == HORIZONTAL)
    return 3;
  if (e == DOWN_RIGHT)
    return 5;
  if (e == DOWN_LEFT)
    return 7;
  if (e == UP_RIGHT)
    return 11;
  if (e == UP_LEFT)
    return 13;
  return 0;
}
constexpr char to_char(std::uint8_t e) {
  if (e == OBSTRUCTION)
    return '#';
  if (e == VERTICAL)
    return '|';
  if (e == HORIZONTAL)
    return '-';
  if (e == DOWN_RIGHT)
    return 'F';
  if (e == DOWN_LEFT)
    return '7';
  if (e == UP_RIGHT)
    return 'L';
  if (e == UP_LEFT)
    return 'J';
  return '.';
}

class Board {
public:
  constexpr Board(std::string_view data) {
    for (int i = 0; i < data.size(); i++) {
      if (data[i] == '\n') {
        width_ = i;
        break;
      }
    }

    board_.reset(new std::uint8_t[data.size()]);
    int pos = 0;
    for (int i = 0; i < data.size(); i++, pos++) {
      auto c = data[i];
      if (c == '.') {
        board_[pos] =
            VERTICAL | HORIZONTAL | DOWN_RIGHT | DOWN_LEFT | UP_RIGHT | UP_LEFT;
      } else if (c == '#') {
        board_[pos] = OBSTRUCTION;
      } else if (c == '|') {
        board_[pos] = VERTICAL;
      } else if (c == '-') {
        board_[pos] = HORIZONTAL;
      } else if (c == 'F') {
        board_[pos] = DOWN_RIGHT;
      } else if (c == '7') {
        board_[pos] = DOWN_LEFT;
      } else if (c == 'L') {
        board_[pos] = UP_RIGHT;
      } else if (c == 'J') {
        board_[pos] = UP_LEFT;
      } else {
        pos--;
      }
    }
    height_ = pos / width_;

    // Nothing on the edges can point toward the edges
    for (int i = 0; i < width_; i++) {
      (*this)(0, i) &= ~(VERTICAL | UP_LEFT | UP_RIGHT);
      (*this)(height_ - 1, i) &= ~(VERTICAL | DOWN_LEFT | DOWN_RIGHT);
    }
    for (int i = 0; i < height_; i++) {
      (*this)(i, 0) &= ~(HORIZONTAL | UP_LEFT | DOWN_LEFT);
      (*this)(i, width_ - 1) &= ~(HORIZONTAL | DOWN_RIGHT | UP_RIGHT);
    }

    // Corners will by construction be resolved here, so we don't need to
    // consider them anymore
  }

  constexpr std::string to_string() const {
    std::string res((width_ + 1) * height_ + 1, '\n');
    int pos = 1;
    for (int r = 0; r < height_; r++) {
      for (int c = 0; c < width_; c++) {
        res[pos++] = to_char((*this)(r, c));
      }
      res[pos++] = '\n';
    }
    return res;
  }

  constexpr std::uint8_t &operator()(int r, int c) {
    if (r < 0 || c < 0 || r >= width_ || c >= height_)
      return dummyObstruction;
    return board_[r * width_ + c];
  }

  constexpr const std::uint8_t &operator()(int r, int c) const {
    return board_[r * width_ + c];
  }

  constexpr void deduceAsMuchAsPossible() {
    int n = width_ * height_;
    int deduced;
    do {
      deduced = 0;

      for (int r = 0; r < height_; r++) {
        for (int c = 0; c < width_; c++) {
          if (isResolved(r, c))
            continue;

          auto &self = (*this)(r, c);
          auto orig = self;

          uint8_t up = (*this)(r - 1, c);
          uint8_t down = (*this)(r + 1, c);
          uint8_t left = (*this)(r, c - 1);
          uint8_t right = (*this)(r, c + 1);

          // For each neighbor, if it points toward us, we have to point back
          // and if it doesn't point toward us, we can't point back.
          if (up == VERTICAL || up == DOWN_RIGHT || up == DOWN_LEFT) {
            self &= (VERTICAL | UP_LEFT | UP_RIGHT);
          } else if (up == HORIZONTAL || up == UP_RIGHT || up == UP_LEFT ||
                     up == OBSTRUCTION) {
            self &= (HORIZONTAL | DOWN_LEFT | DOWN_RIGHT);
          }

          if (down == VERTICAL || down == UP_RIGHT || down == UP_LEFT) {
            self &= (VERTICAL | DOWN_LEFT | DOWN_RIGHT);
          } else if (down == HORIZONTAL || down == DOWN_RIGHT ||
                     down == DOWN_LEFT || down == OBSTRUCTION) {
            self &= (HORIZONTAL | UP_LEFT | UP_RIGHT);
          }

          if (left == HORIZONTAL || left == UP_RIGHT || left == DOWN_RIGHT) {
            self &= (HORIZONTAL | DOWN_LEFT | UP_LEFT);
          } else if (left == VERTICAL || left == DOWN_LEFT || left == UP_LEFT ||
                     left == OBSTRUCTION) {
            self &= (VERTICAL | UP_RIGHT | DOWN_RIGHT);
          }

          if (right == HORIZONTAL || right == UP_LEFT || right == DOWN_LEFT) {
            self &= (HORIZONTAL | DOWN_RIGHT | UP_RIGHT);
          } else if (right == VERTICAL || right == DOWN_RIGHT ||
                     right == UP_RIGHT || right == OBSTRUCTION) {
            self &= (VERTICAL | UP_LEFT | DOWN_LEFT);
          }

          if (self != orig)
            deduced++;
        }
      }
    } while (deduced > 0);
  }

  constexpr bool isResolved(std::uint8_t element) const {
    return element == OBSTRUCTION || element == HORIZONTAL ||
           element == VERTICAL || element == DOWN_RIGHT ||
           element == DOWN_LEFT || element == UP_RIGHT || element == UP_LEFT;
  }

  constexpr bool isResolved(int r, int c) const {
    return isResolved((*this)(r, c));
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
  std::unique_ptr<std::uint8_t[]> board_;
  int height_;
  int width_;
  std::uint8_t dummyObstruction = OBSTRUCTION;
};

constexpr std::size_t getAnswer(std::string_view input) {
  Board board(input);
  board.deduceAsMuchAsPossible();
  return board.cost();
}

constexpr char data[] = {
#embed "input.txt"
};
constexpr std::string_view input_data{data, sizeof(data)};

/*
static_assert(getAnswer("...#..\n"
                        "......\n"
                        "F...F.\n"
                        "L..7..\n"
                        "......\n"
                        "...#..\n") == 290521);
static_assert(getAnswer("F-7\n|#|\nL-J") == 50104);
static_assert(getAnswer("..........\n"
                        ".|.F..|...\n"
                        "..|....-..\n"
                        "...L.F-..J\n"
                        "L...#...-.\n"
                        ".....-...|\n"
                        "..7#L..|..\n"
                        "|.........\n"
                        "..||..-.-.\n"
                        "..........\n") == 1853455);
*/
constexpr auto answer = getAnswer(input_data);
static_assert(answer == 0);
