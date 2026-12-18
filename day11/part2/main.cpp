#include <algorithm>
#include <charconv>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

enum Compare {
  NONE = 0,
  LT = 1,
  GT = 2,
};

template <typename T> constexpr std::string int_to_string(T v) {
  constexpr size_t bufsize = std::numeric_limits<T>::digits10 + 2;
  char buf[bufsize]{};
  const auto res = std::to_chars(buf, buf + bufsize, v);
  return std::string(buf, res.ptr);
}

class Instruction {
public:
  constexpr Instruction(int sign, int64_t offset, Compare comp, int64_t comp_to)
      : sign_(sign), offset_(offset), comp_(comp), comp_to_(comp_to) {}

  constexpr int64_t operator()(int64_t val) const {
    if (comp_ == LT && val >= comp_to_)
      return val;
    if (comp_ == GT && val <= comp_to_)
      return val;

    return sign_ * val + offset_;
  }

  constexpr std::string to_string() const {
    std::string res = "acc = ";
    if (sign_ == 1) {
      res += "acc + " + int_to_string(offset_);
    } else {
      res += int_to_string(offset_) + " - acc";
    }
    if (comp_ == LT) {
      res += " if acc < " + int_to_string(comp_to_);
    } else if (comp_ == GT) {
      res += " if acc > " + int_to_string(comp_to_);
    }
    return res;
  }

  constexpr static Instruction parse(std::string_view s) {
    if (!s.starts_with("acc = "))
      throw std::runtime_error("bad");

    s.remove_prefix(6);
    int sign = s.starts_with("acc") ? 1 : -1;
    int64_t offset;
    if (sign == 1) {
      s.remove_prefix(s.find(" + ") + 3);
      std::from_chars(s.data(), s.data() + s.size(), offset);
    } else {
      auto pos = s.find(" - acc");
      if (pos == std::string_view::npos)
        throw std::runtime_error(std::string(s));
      std::from_chars(s.data(), s.data() + pos, offset);
    }

    Compare comp = NONE;
    int64_t comp_to = 0;
    if (auto pos = s.find("if acc < "); pos != std::string_view::npos) {
      comp = LT;
      s.remove_prefix(pos + 9);
      std::from_chars(s.data(), s.data() + s.size(), comp_to);
    } else if (auto pos = s.find("if acc > "); pos != std::string_view::npos) {
      comp = GT;
      s.remove_prefix(pos + 9);
      std::from_chars(s.data(), s.data() + s.size(), comp_to);
    }

    return Instruction(sign, offset, comp, comp_to);
  }

  constexpr int sign() const { return sign_; }
  constexpr int64_t offset() const { return offset_; }
  constexpr Compare comp() const { return comp_; }
  constexpr int64_t comp_to() const { return comp_to_; }

private:
  int sign_;
  int64_t offset_;
  Compare comp_;
  int64_t comp_to_;
};

/*
static_assert(false, Instruction::parse("acc = acc + 940").to_string());
static_assert(false, Instruction::parse(
                         "acc = acc + 1012746890642 if acc > -12981261577094")
                         .to_string());

static_assert(false,
              Instruction::parse("acc = 898120988966 - acc").to_string());
static_assert(false, Instruction::parse(
                         "acc = 82946125875550 - acc if acc < 41224044319887")
                         .to_string());
*/

constexpr std::vector<Instruction> parseInstructions(std::string_view data) {
  std::vector<Instruction> res;
  while (true) {
    auto pos = data.find_first_of('\n');
    if (pos == std::string_view::npos)
      break;
    auto line = data.substr(0, pos);
    if (line.size() < 3)
      break;
    res.push_back(Instruction::parse(line));
    data.remove_prefix(pos + 1);
  }
  return res;
}

using Range = std::pair<int64_t, int64_t>;

constexpr auto i64_max = std::numeric_limits<int64_t>::max();
constexpr auto i64_min = std::numeric_limits<int64_t>::lowest();

constexpr std::optional<Range> offsetRange(const Range &in, int sign,
                                           int64_t offset) {
  // overflow doesn't seem to be an issue
  if (sign == 1) {
    if (offset == 0)
      return in;

    return std::make_pair(in.first - offset, in.second - offset);
  } else {
    if (offset == 0)
      return std::make_pair(-in.second, -in.first);

    return std::make_pair(-in.second + offset, -in.first + offset);
  }
}

constexpr std::optional<Range> clip(const Range &r, Compare comp,
                                    int threshold) {
  if (comp == LT) {
    if (r.second < threshold)
      return std::nullopt;

    return std::make_pair(r.first < threshold ? threshold : r.first, r.second);
  }

  if (r.first > threshold)
    return std::nullopt;
  return std::make_pair(r.first, r.second > threshold ? threshold : r.second);
}

constexpr void normalizeRanges(std::vector<Range> &ranges) {
  std::sort(ranges.begin(), ranges.end());

  for (size_t i = 1; i < ranges.size(); i++) {
    auto &self = ranges[i];
    auto &prev = ranges[i - 1];

    // If this overlaps or abuts with the one before it, merge them
    if (self.first <= (prev.second + 1)) {
      prev.second = std::max(self.second, prev.second);
      ranges.erase(ranges.begin() + i);
      i--;
      continue;
    }
  }
}

constexpr void backtrace(const Instruction &instruction, const Range &target,
                         std::vector<Range> &result) {
  auto comp = instruction.comp();
  auto comp_to = instruction.comp_to();

  auto shifted = offsetRange(target, instruction.sign(), instruction.offset());

  if (comp == NONE) {
    if (shifted)
      result.push_back(*shifted);
  } else {
    if ((comp == GT && target.second <= comp_to) ||
        (comp == LT && target.first >= comp_to)) {
      result.push_back(target);
    } else if (comp == GT && target.first <= comp_to) {
      result.emplace_back(target.first, comp_to);
    } else if (comp == LT && target.second >= comp_to) {
      result.emplace_back(comp_to, target.second);
    }

    if (shifted) {
      if ((comp == GT && shifted->first > comp_to) ||
          (comp == LT && shifted->second < comp_to)) {
        result.push_back(*shifted);
      } else if (comp == GT && shifted->second > comp_to) {
        result.emplace_back(comp_to + 1, shifted->second);
      } else if (comp == LT && shifted->first < comp_to) {
        result.emplace_back(shifted->first, comp_to - 1);
      }
    }
  }
}

constexpr std::string testBacktrace(std::string_view inst, const Range &rng) {
  std::vector<Range> res;
  backtrace(Instruction::parse(inst), rng, res);
  std::string s = "\n";
  for (const auto &n : res) {
    if (n.first == n.second)
      s += int_to_string(n.first) + "\n";
    else
      s += int_to_string(n.first) + "," + int_to_string(n.second) + "\n";
  }
  return s;
}

#if 0
static_assert(false,
              testBacktrace("acc = acc + 3884768641 if acc > 1699173074746",
                            {464858469258, 465754704381}));

#endif

constexpr std::vector<Range> backtrace(const Instruction &instruction,
                                       const std::vector<Range> &targets) {
  auto comp = instruction.comp();
  auto comp_to = instruction.comp_to();

  std::vector<Range> res;
  for (auto tgt : targets) {
    backtrace(instruction, tgt, res);
  }

  normalizeRanges(res);
  return res;
}

constexpr int64_t evaluate(const std::vector<Instruction> &instructions,
                           int64_t acc) {
  for (const auto &inst : instructions)
    acc = inst(acc);
  return acc;
}

// #define DEBUG 1

constexpr
#ifdef DEBUG
    std::string
#else
    std::size_t
#endif
    getAnswer(std::string_view input, int64_t item_number) {
  auto instructions = parseInstructions(input);
  // instructions.erase(instructions.begin(), instructions.begin() + 22);

  std::vector<Range> ranges{{item_number, item_number}};
  for (auto it = instructions.rbegin(); it != instructions.rend(); ++it) {
    ranges = backtrace(*it, ranges);
  }

#ifdef DEBUG
  for (const auto &n : ranges) {
    if (evaluate(instructions, n.first) != item_number)
      throw std::runtime_error("");
    if (evaluate(instructions, n.second) != item_number)
      throw std::runtime_error("");
  }
  std::string res = "\n";
  for (const auto &n : ranges) {
    if (n.first == n.second)
      res += int_to_string(n.first) + "\n";
    else
      res += int_to_string(n.first) + "," + int_to_string(n.second) + "\n";
  }
  return res;
#else
  std::size_t ans = 0;
  for (const auto &rng : ranges)
    ans += rng.second - rng.first + 1;
  return ans;

#endif
}

constexpr char data[] = {
#embed "input.txt"
};
constexpr std::string_view input_data{data, sizeof(data)};

#define REAL_DATA 1

#ifndef DEBUG
#if REAL_DATA
static_assert(false, int_to_string(getAnswer(input_data, 2026)));
#else
static_assert(false, int_to_string(getAnswer("acc = acc + 48 if acc < 460\n"
                                             "acc = 1538 - acc\n"
                                             "acc = 2109 - acc if acc > 1055\n"
                                             "acc = acc + 513\n"
                                             "acc = acc + -8 if acc > 1554\n"
                                             "acc = 3937 - acc\n"
                                             "acc = 4773 - acc if acc > 2385\n"
                                             "acc = acc + 1 if acc > 2380\n"
                                             "acc = 4765 - acc if acc < 2382\n"
                                             "acc = acc + -1 if acc < 2384\n"
                                             "acc = 4769 - acc if acc < 2385\n"
                                             "acc = acc + -359\n",
                                             2026)));
#endif
#else
#if REAL_DATA
static_assert(false, getAnswer(input_data, 2026));
#else
static_assert(false,
              getAnswer( //
                  "acc = acc + 48 if acc < 460\n"
                  "acc = 1538 - acc\n"
                  "acc = 2109 - acc if acc > 1055\n"
                  "acc = acc + 513\n"
                  "acc = acc + -8 if acc > 1554\n"
                  "acc = 3937 - acc\n"
                  "acc = 4773 - acc if acc > 2385\n"
                  "acc = acc + 1 if acc > 2380\n"
                  "acc = 4765 - acc if acc < 2382\n"
                  "acc = acc + -1 if acc < 2384\n"
                  "acc = 4769 - acc if acc < 2385\n"
                  "acc = acc + -359\n",
                  2026));
#endif
#endif
