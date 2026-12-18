#include <charconv>
#include <stdexcept>
#include <string>
#include <string_view>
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

constexpr int64_t getAnswer(std::string_view input, int64_t item_number) {
  auto instructions = parseInstructions(input);
  for (const auto &instruction : instructions) {
    item_number = instruction(item_number);
  }
  return item_number;
}

constexpr char data[] = {
#embed "input.txt"
};
constexpr std::string_view input_data{data, sizeof(data)};

static_assert(false, int_to_string(getAnswer(input_data, 2026)));
/*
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
*/
