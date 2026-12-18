#pragma once

#include <array>
#include <cstdint>

enum Element : uint8_t {
  OBSTRUCTION = 1,
  VERTICAL = 2,
  HORIZONTAL = 4,
  DOWN_RIGHT = 8,
  DOWN_LEFT = 16,
  UP_RIGHT = 32,
  UP_LEFT = 64,
};

constexpr std::array<Element, 6> kOptions{
    {VERTICAL, HORIZONTAL, DOWN_RIGHT, DOWN_LEFT, UP_RIGHT, UP_LEFT}};

constexpr auto kNotDown = OBSTRUCTION | HORIZONTAL | UP_LEFT | UP_RIGHT;
constexpr bool pointedDown(std::uint8_t e) { return (e & kNotDown) == 0; }

constexpr auto kNotUp = OBSTRUCTION | HORIZONTAL | DOWN_LEFT | DOWN_RIGHT;
constexpr bool pointedUp(std::uint8_t e) { return (e & kNotUp) == 0; }

constexpr auto kNotLeft = OBSTRUCTION | VERTICAL | UP_RIGHT | DOWN_RIGHT;
constexpr bool pointedLeft(std::uint8_t e) { return (e & kNotLeft) == 0; }

constexpr auto kNotRight = OBSTRUCTION | VERTICAL | UP_LEFT | DOWN_LEFT;
constexpr bool pointedRight(std::uint8_t e) { return (e & kNotRight) == 0; }

constexpr auto kDownOptions = VERTICAL | DOWN_RIGHT | DOWN_LEFT;
constexpr bool couldPointDown(std::uint8_t e) {
  return (e & kDownOptions) != 0;
}

constexpr auto kUpOptions = VERTICAL | UP_RIGHT | UP_LEFT;
constexpr bool couldPointUp(std::uint8_t e) { return (e & kUpOptions) != 0; }

constexpr auto kLeftOptions = HORIZONTAL | UP_LEFT | DOWN_LEFT;
constexpr bool couldPointLeft(std::uint8_t e) {
  return (e & kLeftOptions) != 0;
}

constexpr auto kRightOptions = HORIZONTAL | UP_RIGHT | DOWN_RIGHT;
constexpr bool couldPointRight(std::uint8_t e) {
  return (e & kRightOptions) != 0;
}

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

constexpr bool selfUpDownLeftRightHasConflict(uint8_t self, uint8_t up,
                                              uint8_t down, uint8_t left,
                                              uint8_t right) {
  return (pointedDown(up) && !couldPointUp(self)) ||
         (pointedUp(self) && !couldPointDown(up)) ||
         (pointedUp(down) && !couldPointDown(self)) ||
         (pointedDown(self) && !couldPointUp(down)) ||
         (pointedRight(left) && !couldPointLeft(self)) ||
         (pointedLeft(self) && !couldPointRight(left)) ||
         (pointedLeft(right) && !couldPointRight(self)) ||
         (pointedRight(self) && !couldPointLeft(right));
}
