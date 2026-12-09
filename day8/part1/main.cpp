#include <algorithm>
#include <string>
#include <string_view>

constexpr std::string getAnswer(std::string_view seed, int start, int length) {
  int needed = start + length;

  std::string answer;
  answer.reserve(needed * 2);

  answer += seed;
  int n = 1;
  while (answer.size() < needed) {
    std::string_view extract = std::string_view(answer.data() + n - 1, n);
    answer.append(extract.rbegin(), extract.rend());
    n++;
  }

  return answer.substr(start, length);
}

// constexpr std::string_view seed = "abcde";
// constexpr int start = 60;
// constexpr int length = 8;

constexpr std::string_view seed = "krdhjtcf";
constexpr int start = 1589;
constexpr int length = 16;

static_assert(false, getAnswer(seed, start - 1, length));
