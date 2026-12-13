#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <flat_map>
#include <flat_set>
#include <memory>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <tuple>
#include <variant>
#include <vector>

#include "int_to_string.h"
#include "matrix.h"

// I is at 1,2
// J is between K and L
// J is +3,+4 from I
// M is -2,-3 from J

// A * x = b
// [ 1  0  0  0  0] [Ix Iy]   [ 1  2]
// [-1  3 -1 -1  0] [Jx Jy] = [ 3  4]
// [-1  0  1  0  0] [Kx Ky]   [ 4  8]
// [-1  2 -1  0  0] [Lx Ly]   [ 0  0]
// [ 0  0  0 -1  1] [Mx My]   [ 0  0]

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

  constexpr bool
  tryResolve(std::flat_map<std::string, std::array<int, 2>> &known) const {
    auto entity_it = known.find(entity);
    auto entity_known = entity_it != known.end();
    auto from_it = known.find(from);
    auto from_known = from_it != known.end();

    if (entity_known && from_known)
      return true;

    // If we know where the entity (LHS) is, but not the from (RHS), subtract
    // the offset
    if (entity_known) {
      const auto &loc = entity_it->second;
      known[from] = {loc[0] - offset[0], loc[1] - offset[1]};
      return true;
    }

    // If we know the from (RHS), but not the entity (LHS), add the offset
    if (from_known) {
      const auto &loc = from_it->second;
      known[entity] = {loc[0] + offset[0], loc[1] + offset[1]};
      return true;
    }

    return false; // We know nothing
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
    auto dep_a = std::string(
        line.substr(is_between_loc + 12, and_loc - is_between_loc - 12));
    auto dep_b = std::string(line.substr(and_loc + 5));

    if (dep_b < dep_a)
      std::swap(dep_a, dep_b);

    return Between{.entity = std::string(entity),
                   .dependencies = {dep_a, dep_b}};
  }

  std::string entity;
  std::array<std::string, 2> dependencies;

  constexpr bool
  tryResolve(std::flat_map<std::string, std::array<int, 2>> &known) const {
    auto entity_it = known.find(entity);
    auto dep1_it = known.find(dependencies[0]);
    auto dep2_it = known.find(dependencies[1]);
    bool entity_known = entity_it != known.end();
    bool dep1_known = dep1_it != known.end();
    bool dep2_known = dep2_it != known.end();

    // If we know everything the rule is resolved
    if (entity_known && dep1_known && dep2_known)
      return true;

    // We can compute the third from 2 known
    if (entity_known && dep1_known && !dep2_known) {
      const auto &dep1_loc = dep1_it->second;
      const auto &entity_loc = entity_it->second;
      int dx = entity_loc[0] - dep1_loc[0];
      int dy = entity_loc[1] - dep1_loc[1];
      known[dependencies[1]] = {entity_loc[0] + dx, entity_loc[1] + dy};
      return true;
    } else if (entity_known && !dep1_known && dep2_known) {
      const auto &dep2_loc = dep2_it->second;
      const auto &entity_loc = entity_it->second;
      int dx = dep2_loc[0] - entity_loc[0];
      int dy = dep2_loc[1] - entity_loc[1];
      known[dependencies[0]] = {entity_loc[0] - dx, entity_loc[1] - dy};
      return true;
    } else if (!entity_known && dep1_known && dep2_known) {
      const auto &dep1_loc = dep1_it->second;
      const auto &dep2_loc = dep2_it->second;
      known[entity] = {(dep1_loc[0] + dep2_loc[0]) / 2,
                       (dep1_loc[1] + dep2_loc[1]) / 2};
      return true;
    }

    return false;
  }
};

constexpr std::tuple<Matrix<int>, Matrix<int>, std::vector<std::string>>
setupLinearSystem(std::string_view data, std::string_view item) {
  std::flat_map<std::string, int> entities;
  entities[std::string(item)] = 0;
  std::flat_map<std::string, std::array<int, 2>> static_rules;
  std::vector<RelativeOffset> offset_rules;
  std::vector<Between> between_rules;
  int idx = 1;
  auto recordEntity = [&](std::string_view entity) {
    std::string e(entity);
    if (!entities.contains(e)) {
      entities[e] = idx++;
    }
  };
  for (auto subrange : std::views::split(data, '\n')) {
    auto line = std::string_view{std::ranges::begin(subrange),
                                 std::ranges::end(subrange)};
    if (line.empty())
      continue;

    if (auto res = StaticLocation::parse(line); res) {
      static_rules[res->entity] = res->location;
      recordEntity(res->entity);
    } else if (auto res = RelativeOffset::parse(line); res) {
      offset_rules.emplace_back(*res);
      recordEntity(res->entity);
      recordEntity(res->from);
    } else if (auto res = Between::parse(line); res) {
      between_rules.emplace_back(*res);
      recordEntity(res->entity);
      recordEntity(res->dependencies[0]);
      recordEntity(res->dependencies[1]);
    }
  }

  int n = entities.size();
  Matrix A(n, n, 0), b(n, 2, 0);
  for (const auto &item : static_rules) {
    auto i = entities.at(item.first);
    A(i, i) = 1;
    b(i, 0) = item.second[0];
    b(i, 1) = item.second[1];
  }

  for (const auto &item : offset_rules) {
    auto ent_i = entities.at(item.entity);
    auto from_i = entities.at(item.from);
    A(ent_i, ent_i) += 1;
    A(ent_i, from_i) += -1;
    b(ent_i, 0) += item.offset[0];
    b(ent_i, 1) += item.offset[1];
    A(from_i, ent_i) += 1;
    A(from_i, from_i) += -1;
    b(from_i, 0) += item.offset[0];
    b(from_i, 1) += item.offset[1];
  }

  for (const auto &item : between_rules) {
    auto ent_i = entities.at(item.entity);
    auto dep0_i = entities.at(item.dependencies[0]);
    auto dep1_i = entities.at(item.dependencies[1]);

    A(ent_i, ent_i) += 2;
    A(ent_i, dep0_i) += -1;
    A(ent_i, dep1_i) += -1;
    A(dep0_i, ent_i) += 2;
    A(dep0_i, dep0_i) += -1;
    A(dep0_i, dep1_i) += -1;
    A(dep1_i, ent_i) += 2;
    A(dep1_i, dep0_i) += -1;
    A(dep1_i, dep1_i) += -1;
  }

  std::vector<std::string> ent(entities.size());
  for (const auto &item : entities) {
    ent[item.second] = item.first;
  }

  return std::make_tuple(std::move(A), std::move(b), std::move(ent));
}

constexpr Matrix<double> solveLinearSystem(const Matrix<int> &A,
                                           const Matrix<int> &b) {
  return A.gj_inv().mul(b);
}

template <typename T> constexpr T cx_round(T x) noexcept {
  if (x > 0.0) {
    T floor_val = static_cast<T>(static_cast<int64_t>(x));
    return (x - floor_val >= static_cast<T>(0.5))
               ? floor_val + static_cast<T>(1.0)
               : floor_val;
  } else {
    T ceil_val = static_cast<T>(static_cast<int64_t>(x));
    return (ceil_val - x >= static_cast<T>(0.5))
               ? ceil_val - static_cast<T>(1.0)
               : ceil_val;
  }
}

constexpr std::string getAnswer(std::string_view data, std::string_view item) {
  auto [A, b, entities] = setupLinearSystem(data, item);

  // auto x = solveLinearSystem(A, b);

  auto Ainv = A.gj_inv();
  auto Ainv_row1 = Matrix<double>(1, Ainv.cols());
  for (size_t c = 0; c < Ainv.cols(); c++)
    Ainv_row1(0, c) = Ainv(0, c);

  auto x = Ainv_row1.mul(b);

#if 0
  std::string s = "\n";
  for (const auto &e : entities) {
    s += e + "\n";
  }
  s += "\n" + A.to_string(3) + "\n" + b.to_string() + "\n" + Ainv.to_string(3) +
       "\n" + Ainv.mul(A).to_string(3) + "\n" + x.to_string(3);

  return s;
#else

  return int_to_string(static_cast<int64_t>(cx_round(x(0, 0)))) + "," +
         int_to_string(static_cast<int64_t>(cx_round(x(0, 1))));
#endif
}

constexpr char data[] = {
#embed "input.txt"
    // #embed "sample.txt"
};
constexpr std::string_view input_data{data, sizeof(data)};

// static_assert(false, getAnswer(input_data, "SHOVEL"));
static_assert(false, getAnswer(input_data, "X"));
