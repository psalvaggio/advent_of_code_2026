#include <array>
#include <charconv>
#include <cmath>
#include <flat_map>
#include <flat_set>
#include <optional>
#include <ranges>
#include <string_view>
#include <variant>
#include <vector>

struct StaticLocation {
  constexpr static std::optional<StaticLocation> parse(std::string_view line) {
    if (auto pos = line.find(" is at "); pos != std::string_view::npos) {
      auto entity = line.substr(0, pos);
      auto loc = line.substr(pos + 7);
      if (auto comma_pos = loc.find(","); comma_pos != std::string_view::npos) {
        int x = 0, y = 0;
        std::from_chars(loc.data(), loc.data() + comma_pos, x);
        std::from_chars(loc.data() + comma_pos + 1, loc.data() + loc.size(), y);

        return StaticLocation{.entity = std::string(entity),
                              .location = {x, y}};
      }
    }
    return std::nullopt;
  }

  std::string entity;
  std::array<int, 2> location;

  constexpr void getDependencies(std::vector<std::string> &deps) const {
    deps.clear();
  }

  constexpr std::array<int, 2>
  getLocation(std::span<const std::array<int, 2>> deps) const {
    return location;
  }
};

/*
static_assert(StaticLocation::parse("FGWKR is at 16420,16554")->entity ==
              "FGWKR");
static_assert(StaticLocation::parse("FGWKR is at 16420,16554")->location[0] ==
              16420);
static_assert(StaticLocation::parse("FGWKR is at 16420,16554")->location[1] ==
              16554);
*/

struct RelativeOffset {
  constexpr static std::optional<RelativeOffset> parse(std::string_view line) {
    auto is_loc = line.find(" is ");
    auto from_loc = line.find(" from ");
    if (is_loc == std::string_view::npos || from_loc == std::string_view::npos)
      return std::nullopt;

    auto entity = line.substr(0, is_loc);
    auto offset = line.substr(is_loc + 4, from_loc - is_loc - 4);
    auto from = line.substr(from_loc + 6);

    auto comma_pos = offset.find(",");
    if (comma_pos == std::string_view::npos)
      return std::nullopt;

    auto dx_str = offset.substr(0, comma_pos);
    if (dx_str.starts_with("+"))
      dx_str.remove_prefix(1);
    auto dy_str = offset.substr(comma_pos + 1);
    if (dy_str.starts_with("+"))
      dy_str.remove_prefix(1);

    int dx = 0, dy = 0;
    std::from_chars(dx_str.data(), dx_str.data() + dx_str.size(), dx);
    std::from_chars(dy_str.data(), dy_str.data() + dy_str.size(), dy);

    return RelativeOffset{.entity = std::string(entity),
                          .from = std::string(from),
                          .offset = {dx, dy}};
  }

  std::string entity;
  std::string from;
  std::array<int, 2> offset;

  constexpr void getDependencies(std::vector<std::string> &deps) const {
    deps.clear();
    deps.push_back(from);
  }

  constexpr std::array<int, 2>
  getLocation(std::span<const std::array<int, 2>> deps) const {
    return {deps[0][0] + offset[0], deps[0][1] + offset[1]};
  }
};

/*
static_assert(RelativeOffset::parse("PTQK is +207,-30 from PRKKT")->entity ==
              "PTQK");
static_assert(RelativeOffset::parse("PTQK is +207,-30 from PRKKT")->from ==
              "PRKKT");
static_assert(RelativeOffset::parse("PTQK is +207,-30 from PRKKT")->offset[0] ==
              207);
static_assert(RelativeOffset::parse("PTQK is +207,-30 from PRKKT")->offset[1] ==
              -30);
*/

struct Between {
  constexpr static std::optional<Between> parse(std::string_view line) {
    auto is_between_loc = line.find(" is between ");
    auto and_loc = line.find(" and ");
    if (is_between_loc == std::string_view::npos ||
        and_loc == std::string_view::npos)
      return std::nullopt;

    auto entity = line.substr(0, is_between_loc);
    auto dep_a =
        line.substr(is_between_loc + 12, and_loc - is_between_loc - 12);
    auto dep_b = line.substr(and_loc + 5);

    return Between{.entity = std::string(entity),
                   .dependencies = {std::string(dep_a), std::string(dep_b)}};
  }

  std::string entity;
  std::array<std::string, 2> dependencies;

  constexpr void getDependencies(std::vector<std::string> &deps) const {
    deps.clear();
    deps.push_back(dependencies[0]);
    deps.push_back(dependencies[1]);
  }

  constexpr std::array<int, 2>
  getLocation(std::span<const std::array<int, 2>> deps) const {
    return {(deps[0][0] + deps[1][0]) / 2, (deps[0][1] + deps[1][1]) / 2};
  }
};

/*
static_assert(Between::parse("PB is between CJP and HNPDKD")->entity == "PB");
static_assert(Between::parse("PB is between CJP and HNPDKD")->dependencies[0] ==
              "CJP");
static_assert(Between::parse("PB is between CJP and HNPDKD")->dependencies[1] ==
              "HNPDKD");
*/

using Rule = std::variant<StaticLocation, RelativeOffset, Between>;

constexpr std::array<int, 2> getAnswer(std::string_view data) {
  std::vector<Rule> rules;
  for (auto subrange : std::views::split(data, '\n')) {
    auto line = std::string_view{std::ranges::begin(subrange),
                                 std::ranges::end(subrange)};
    if (line.empty())
      continue;

    if (auto res = StaticLocation::parse(line); res) {
      rules.emplace_back(*res);
    } else if (auto res = RelativeOffset::parse(line); res) {
      rules.emplace_back(*res);
    } else if (auto res = Between::parse(line); res) {
      rules.emplace_back(*res);
    }
  }

  std::flat_map<std::string, Rule> entity_map;
  std::flat_map<std::string, std::array<int, 2>> known;

  for (const auto &rule : rules) {
    std::string entity = rule.visit([](const auto &r) { return r.entity; });
    entity_map[entity] = rule;
    if (std::holds_alternative<StaticLocation>(rule)) {
      known[entity] = std::get<StaticLocation>(rule).location;
    }
  }

  std::vector<std::string> frontier{"SHOVEL"};
  std::flat_set<std::string> needed{"SHOVEL"};
  std::vector<std::string> deps;
  while (!frontier.empty()) {
    auto last = frontier.back();
    frontier.pop_back();
    if (known.contains(last))
      continue;
    const auto &rule = entity_map.at(last);
    rule.visit([&](const auto &r) { r.getDependencies(deps); });
    for (const auto &d : deps) {
      if (!needed.contains(d)) {
        frontier.push_back(d);
        needed.insert(d);
      }
    }
  }

  std::vector<std::array<int, 2>> dep_locs;
  while (!needed.empty()) {
    for (auto it = needed.begin(); it != needed.end();) {
      const auto &rule = entity_map.at(*it);
      rule.visit([&](const auto &r) { r.getDependencies(deps); });

      dep_locs.clear();
      for (const auto &dep : deps) {
        if (auto dep_it = known.find(dep); dep_it != known.end()) {
          dep_locs.push_back(dep_it->second);
        } else {
          break;
        }
      }

      if (dep_locs.size() == deps.size()) {
        known[*it] =
            rule.visit([&](const auto &r) { return r.getLocation(dep_locs); });
        it = needed.erase(it);
      } else {
        ++it;
      }
    }
  }

  return known.at("SHOVEL");
}

constexpr char data[] = {
#embed "input.txt"
};
constexpr std::string_view input_data{data, sizeof(data)};

constexpr auto answer = getAnswer(input_data);
static_assert(answer[0] == 0);
static_assert(answer[1] == 0);
