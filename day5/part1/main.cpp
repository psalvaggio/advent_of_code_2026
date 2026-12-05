#include <charconv>
#include <cmath>
#include <cstdint>
#include <flat_set>
#include <numeric>
#include <ranges>
#include <string_view>
#include <variant>
#include <vector>

using int_t = std::uint32_t;

class NumberKey {
public:
  constexpr NumberKey(int_t key) : key_(key) {}
  constexpr int_t operator()(int_t value) const { return value * 10 + key_; }

private:
  int_t key_;
};

class MultiplyKey {
public:
  constexpr MultiplyKey(int_t key) : key_(key) {}
  constexpr int_t operator()(int_t value) const { return value * key_; }

private:
  int_t key_;
};

class DivideKey {
public:
  constexpr DivideKey(int_t key) : key_(key) {}
  constexpr int_t operator()(int_t value) const { return value / key_; }

private:
  int_t key_;
};

class ReplaceKey {
public:
  constexpr ReplaceKey(int_t src, int_t dst) : src_(src), dst_(dst) {}
  constexpr int_t operator()(int_t value) const {
    if (value == 0 && src_ == 0)
      return dst_;

    int_t res = 0;
    int_t place = 1;
    while (value > 0) {
      int_t digit = value % 10;
      if (digit == src_)
        digit = dst_;
      res += digit * place;
      place *= 10;
      value /= 10;
    }
    return res;
  }

private:
  int_t src_, dst_;
};

// static_assert(ReplaceKey(1, 8)(101) == 808);
// static_assert(ReplaceKey(0, 8)(0) == 8);
// static_assert(ReplaceKey(0, 8)(123) == 123);

class OctalKey {
public:
  constexpr OctalKey() {}

  constexpr int_t operator()(int_t value) const {
    int_t res = 0;
    int_t place = 1;
    while (value > 0) {
      int digit = value & 7;
      res += digit * place;
      place *= 10;
      value /= 8;
    }
    return res;
  }
};

// static_assert(OctalKey()(123) == 173);
// static_assert(OctalKey()(173) == 255);

class BackspaceKey {
public:
  constexpr BackspaceKey() {}

  constexpr int_t operator()(int_t value) const { return value / 10; }
};

using Key = std::variant<NumberKey, MultiplyKey, DivideKey, ReplaceKey,
                         OctalKey, BackspaceKey>;

constexpr int getAnswer(std::string_view input_data) {
  int res = 0;

  std::vector<Key> keys;
  for (auto subrange : std::views::split(input_data, ' ')) {
    auto token = std::string_view{std::ranges::begin(subrange),
                                  std::ranges::end(subrange)};
    if (token.ends_with('\n'))
      token.remove_suffix(1);
    if (token.size() == 0)
      continue;

    if (!token.starts_with('[') || !token.ends_with(']'))
      throw std::runtime_error("bad input");

    token.remove_prefix(1);
    token.remove_suffix(1);
    if (token == "bksp") {
      keys.push_back(BackspaceKey());
    } else if (token == "oct") {
      keys.push_back(OctalKey());
    } else if (token[0] == '*') {
      token.remove_prefix(1);
      int key = 0;
      std::from_chars(token.data(), token.data() + token.size(), key);
      keys.push_back(MultiplyKey(key));
    } else if (token[0] == '/') {
      token.remove_prefix(1);
      int key = 0;
      std::from_chars(token.data(), token.data() + token.size(), key);
      keys.push_back(DivideKey(key));
    } else if (auto pos = token.find("->"); pos != std::string_view::npos) {
      int src = 0, dst = 0;
      std::from_chars(token.data(), token.data() + pos, src);
      std::from_chars(token.data() + pos + 2, token.data() + token.size(), dst);
      keys.push_back(ReplaceKey(src, dst));
    } else {
      int key = 0;
      std::from_chars(token.data(), token.data() + token.size(), key);
      keys.push_back(NumberKey(key));
    }
  }

  std::flat_set<int_t> possible;
  possible.insert(0);

  for (const auto &firstKey : keys) {
    int value = 0;

    // Filter to only first keys that change the 0, anything else is redundant.
    firstKey.visit([&](auto key) { value = key(value); });
    if (value == 0)
      continue;

    for (const auto &secondKey : keys) {
      int value1 = value;
      secondKey.visit([&](auto key) { value1 = key(value1); });
      if (value1 == 0)
        continue; // Going back to 0 is redundant

      possible.insert(value1);

      for (const auto &thirdKey : keys) {
        int value2 = value1;
        thirdKey.visit([&](auto key) { value2 = key(value2); });
        possible.insert(value2);
      }
    }
  }

  return std::accumulate(possible.begin(), possible.end(), 0);
}

static_assert(getAnswer("[9] [*9] [/2] [1->9] [oct] [bksp]") == 4268);

constexpr char data[] = {
#embed "input.txt"
};
constexpr std::string_view input_data{data, sizeof(data)};

constexpr int answer = getAnswer(input_data);
static_assert(answer == 0);
