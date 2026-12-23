#pragma once
// How a soldier dies in the arcade, step by step, measured in the player's clip of Fio of 2026-12-23 at two pictures a step: which picture, how far ahead of where
// she stood it goes (back is less than 0) and how high over the floor. Written by logs/clips/ty3/header.py from what was found in it. The second common
// death, along the first one's path, and the sword's, two steps a picture, are not in the clip.
#include <cstdint>

namespace msa::deaths {

enum class Set : std::uint8_t { Shot, Tumble, Knife, Sword, Burn, Blaze, Charred, Shock };

struct Step {
    Set set;
    std::uint8_t frame;
    std::int8_t ahead;
    std::int16_t up;
};

constexpr int kShotLands = 26;
constexpr Step kShotWay[] = {
    {Set::Shot, 0, 3, 9}, {Set::Shot, 0, 1, 18}, {Set::Shot, 1, 2, 26}, {Set::Shot, 2, 2, 36}, {Set::Shot, 2, 1, 42}, {Set::Shot, 3, -4, 45},
    {Set::Shot, 3, -6, 49}, {Set::Shot, 3, -6, 52}, {Set::Shot, 4, -6, 58}, {Set::Shot, 4, -6, 59}, {Set::Shot, 4, -7, 60}, {Set::Shot, 4, -7, 61},
    {Set::Shot, 5, -9, 63}, {Set::Shot, 5, -9, 63}, {Set::Shot, 5, -10, 62}, {Set::Shot, 5, -9, 58}, {Set::Shot, 5, -9, 58}, {Set::Shot, 6, -8, 51},
    {Set::Shot, 6, -7, 47}, {Set::Shot, 6, -8, 43}, {Set::Shot, 6, -8, 38}, {Set::Shot, 6, -7, 33}, {Set::Shot, 7, -7, 25}, {Set::Shot, 7, -7, 19},
    {Set::Shot, 7, -7, 12}, {Set::Shot, 7, -6, 5}, {Set::Shot, 8, -6, 0}, {Set::Shot, 8, -5, 0}, {Set::Shot, 8, -4, 0}, {Set::Shot, 8, -3, 0},
    {Set::Shot, 8, -2, 0}, {Set::Shot, 8, -2, 0}, {Set::Shot, 9, -6, 0}, {Set::Shot, 9, -6, 0}, {Set::Shot, 9, -5, 0}, {Set::Shot, 10, -8, 0},
    {Set::Shot, 10, -7, 0}, {Set::Shot, 10, -7, 0}, {Set::Shot, 10, -7, 0}, {Set::Shot, 11, -5, 0}, {Set::Shot, 11, -5, 0}, {Set::Shot, 11, -5, 0},
    {Set::Shot, 12, -4, 0}, {Set::Shot, 12, -4, 0}, {Set::Shot, 12, -4, 0}, {Set::Shot, 13, -1, 0}, {Set::Shot, 13, -1, 0}, {Set::Shot, 14, 1, 0},
    {Set::Shot, 14, 1, 0}, {Set::Shot, 14, 1, 0}, {Set::Shot, 15, 4, 0}, {Set::Shot, 15, 4, 0}, {Set::Shot, 16, 9, 0}, {Set::Shot, 16, 9, 0},
    {Set::Shot, 17, 11, 0}, {Set::Shot, 17, 11, 0}, {Set::Shot, 17, 11, 0},
};
constexpr int kTumbleLands = 26;
constexpr Step kTumbleWay[] = {
    {Set::Tumble, 0, 0, 9}, {Set::Tumble, 1, 0, 18}, {Set::Tumble, 2, -1, 26}, {Set::Tumble, 2, -2, 36}, {Set::Tumble, 3, -3, 42}, {Set::Tumble, 3, -4, 45},
    {Set::Tumble, 3, -5, 49}, {Set::Tumble, 3, -6, 52}, {Set::Tumble, 3, -8, 58}, {Set::Tumble, 3, -8, 59}, {Set::Tumble, 3, -9, 60}, {Set::Tumble, 3, -9, 61},
    {Set::Tumble, 3, -10, 63}, {Set::Tumble, 3, -10, 63}, {Set::Tumble, 3, -10, 62}, {Set::Tumble, 3, -10, 58}, {Set::Tumble, 3, -10, 58}, {Set::Tumble, 3, -10, 52},
    {Set::Tumble, 3, -10, 48}, {Set::Tumble, 3, -10, 44}, {Set::Tumble, 3, -9, 39}, {Set::Tumble, 3, -9, 34}, {Set::Tumble, 3, -9, 25}, {Set::Tumble, 3, -9, 19},
    {Set::Tumble, 3, -9, 12}, {Set::Tumble, 3, -9, 5}, {Set::Tumble, 4, -9, 0}, {Set::Tumble, 4, -9, 0}, {Set::Tumble, 5, -9, 0}, {Set::Tumble, 5, -9, 0},
    {Set::Tumble, 6, -9, 0}, {Set::Tumble, 6, -9, 0}, {Set::Tumble, 7, -9, 0}, {Set::Tumble, 7, -9, 0}, {Set::Tumble, 8, -9, 0}, {Set::Tumble, 8, -9, 0},
    {Set::Tumble, 9, -9, 0}, {Set::Tumble, 9, -9, 0}, {Set::Tumble, 10, -9, 0}, {Set::Tumble, 10, -9, 0}, {Set::Tumble, 11, -9, 0}, {Set::Tumble, 11, -9, 0},
    {Set::Tumble, 12, -9, 0}, {Set::Tumble, 12, -9, 0}, {Set::Tumble, 13, -9, 0}, {Set::Tumble, 13, -9, 0}, {Set::Tumble, 14, -9, 0}, {Set::Tumble, 14, -9, 0},
    {Set::Tumble, 15, -9, 0}, {Set::Tumble, 15, -9, 0}, {Set::Tumble, 16, -9, 0}, {Set::Tumble, 16, -9, 0}, {Set::Tumble, 17, -9, 0}, {Set::Tumble, 17, -9, 0},
};
constexpr int kKnifeLands = 0;
constexpr Step kKnifeWay[] = {
    {Set::Knife, 0, 0, 0}, {Set::Knife, 0, 0, 0}, {Set::Knife, 0, 0, 0}, {Set::Knife, 1, 0, 0}, {Set::Knife, 1, 0, 0}, {Set::Knife, 2, 0, 0},
    {Set::Knife, 2, 0, 0}, {Set::Knife, 2, 0, 0}, {Set::Knife, 2, 0, 0}, {Set::Knife, 3, 0, 0}, {Set::Knife, 3, 0, 0}, {Set::Knife, 4, 0, 0},
    {Set::Knife, 4, 0, 0}, {Set::Knife, 5, 0, 0}, {Set::Knife, 5, 0, 0}, {Set::Knife, 5, 0, 0}, {Set::Knife, 6, 0, 0}, {Set::Knife, 6, 0, 0},
    {Set::Knife, 6, 0, 0}, {Set::Knife, 6, 0, 0}, {Set::Knife, 7, 0, 0}, {Set::Knife, 7, 0, 0}, {Set::Knife, 7, 0, 0}, {Set::Knife, 7, 0, 0},
    {Set::Knife, 8, 0, 0}, {Set::Knife, 8, 0, 0}, {Set::Knife, 8, 0, 0}, {Set::Knife, 8, 0, 0}, {Set::Knife, 9, 0, 0}, {Set::Knife, 9, 0, 0},
    {Set::Knife, 9, 0, 0}, {Set::Knife, 10, 0, 0}, {Set::Knife, 10, 0, 0}, {Set::Knife, 11, 0, 0}, {Set::Knife, 12, 0, 0}, {Set::Knife, 12, 0, 0},
    {Set::Knife, 13, 0, 0}, {Set::Knife, 13, 0, 0}, {Set::Knife, 13, 0, 0}, {Set::Knife, 13, 0, 0}, {Set::Knife, 14, 0, 0}, {Set::Knife, 14, 0, 0},
    {Set::Knife, 14, 0, 0}, {Set::Knife, 14, 0, 0}, {Set::Knife, 14, 0, 0}, {Set::Knife, 15, 0, 0}, {Set::Knife, 15, 0, 0}, {Set::Knife, 15, 0, 0},
    {Set::Knife, 15, 0, 0}, {Set::Knife, 16, 0, 0}, {Set::Knife, 16, 0, 0}, {Set::Knife, 16, 0, 0}, {Set::Knife, 16, 0, 0}, {Set::Knife, 17, 0, 0},
    {Set::Knife, 17, 0, 0}, {Set::Knife, 18, 0, 0}, {Set::Knife, 18, 0, 0}, {Set::Knife, 19, 0, 0}, {Set::Knife, 19, 0, 0}, {Set::Knife, 20, 0, 0},
    {Set::Knife, 20, 0, 0}, {Set::Knife, 20, 0, 0}, {Set::Knife, 20, 0, 0},
};
constexpr int kSwordLands = 0;
constexpr Step kSwordWay[] = {
    {Set::Sword, 0, 0, 0}, {Set::Sword, 0, 0, 0}, {Set::Sword, 1, 0, 0}, {Set::Sword, 1, 0, 0}, {Set::Sword, 2, 0, 0}, {Set::Sword, 2, 0, 0},
    {Set::Sword, 3, 0, 0}, {Set::Sword, 3, 0, 0}, {Set::Sword, 4, 0, 0}, {Set::Sword, 4, 0, 0}, {Set::Sword, 5, 0, 0}, {Set::Sword, 5, 0, 0},
    {Set::Sword, 6, 0, 0}, {Set::Sword, 6, 0, 0}, {Set::Sword, 7, 0, 0}, {Set::Sword, 7, 0, 0}, {Set::Sword, 8, 0, 0}, {Set::Sword, 8, 0, 0},
    {Set::Sword, 9, 0, 0}, {Set::Sword, 9, 0, 0}, {Set::Sword, 10, 0, 0}, {Set::Sword, 10, 0, 0}, {Set::Sword, 11, 0, 0}, {Set::Sword, 11, 0, 0},
    {Set::Sword, 12, 0, 0}, {Set::Sword, 12, 0, 0}, {Set::Sword, 13, 0, 0}, {Set::Sword, 13, 0, 0}, {Set::Sword, 14, 0, 0}, {Set::Sword, 14, 0, 0},
    {Set::Sword, 15, 0, 0}, {Set::Sword, 15, 0, 0}, {Set::Sword, 16, 0, 0}, {Set::Sword, 16, 0, 0}, {Set::Sword, 17, 0, 0}, {Set::Sword, 17, 0, 0},
    {Set::Sword, 18, 0, 0}, {Set::Sword, 18, 0, 0}, {Set::Sword, 19, 0, 0}, {Set::Sword, 19, 0, 0},
};
constexpr int kFireLands = 25;
constexpr Step kFireWay[] = {
    {Set::Burn, 0, 0, 2}, {Set::Burn, 0, -2, 11}, {Set::Burn, 1, 0, 18}, {Set::Burn, 2, 0, 25}, {Set::Burn, 3, 0, 33}, {Set::Burn, 4, 0, 44},
    {Set::Burn, 5, 0, 48}, {Set::Burn, 6, 0, 43}, {Set::Burn, 6, 0, 46}, {Set::Burn, 7, 0, 49}, {Set::Blaze, 0, 0, 55}, {Set::Blaze, 0, 0, 56},
    {Set::Blaze, 0, 1, 55}, {Set::Blaze, 1, 0, 54}, {Set::Blaze, 1, 1, 52}, {Set::Blaze, 2, 0, 42}, {Set::Blaze, 2, 0, 39}, {Set::Blaze, 2, 1, 35},
    {Set::Blaze, 2, 0, 31}, {Set::Blaze, 3, 0, 28}, {Set::Blaze, 3, 1, 23}, {Set::Blaze, 3, 1, 17}, {Set::Blaze, 0, 2, 17}, {Set::Blaze, 0, 2, 10},
    {Set::Blaze, 0, 3, 3}, {Set::Blaze, 1, 4, 0}, {Set::Blaze, 1, 5, 0}, {Set::Blaze, 1, 6, 0}, {Set::Blaze, 1, 7, 0}, {Set::Blaze, 2, 7, 0},
    {Set::Blaze, 2, 7, 0}, {Set::Blaze, 2, 8, 0}, {Set::Blaze, 3, 8, 0}, {Set::Blaze, 3, 9, 0}, {Set::Charred, 0, 0, 0}, {Set::Charred, 0, 0, 0},
    {Set::Charred, 0, 0, 0}, {Set::Charred, 1, 0, 0}, {Set::Charred, 1, 0, 0}, {Set::Charred, 1, 0, 0}, {Set::Charred, 2, 0, 0}, {Set::Charred, 2, 0, 0},
    {Set::Charred, 2, 0, 0}, {Set::Charred, 2, 0, 0}, {Set::Charred, 3, 0, 0}, {Set::Charred, 3, 0, 0}, {Set::Charred, 3, 0, 0}, {Set::Charred, 3, 0, 0},
    {Set::Charred, 4, 0, 0}, {Set::Charred, 4, 0, 0}, {Set::Charred, 5, 0, 0}, {Set::Charred, 5, 0, 0}, {Set::Charred, 6, 0, 0}, {Set::Charred, 6, 0, 0},
    {Set::Charred, 7, 0, 0}, {Set::Charred, 7, 0, 0}, {Set::Charred, 7, 0, 0}, {Set::Charred, 8, 0, 0}, {Set::Charred, 8, 0, 0}, {Set::Charred, 9, 0, 0},
    {Set::Charred, 9, 0, 0}, {Set::Charred, 9, 0, 0}, {Set::Charred, 10, 0, 0}, {Set::Charred, 10, 0, 0}, {Set::Charred, 10, 0, 0}, {Set::Charred, 11, 0, 0},
    {Set::Charred, 11, 0, 0}, {Set::Charred, 11, 0, 0}, {Set::Charred, 11, 0, 0}, {Set::Charred, 12, 0, 0}, {Set::Charred, 12, 0, 0}, {Set::Charred, 12, 0, 0},
    {Set::Charred, 13, 0, 0}, {Set::Charred, 13, 0, 0}, {Set::Charred, 13, 0, 0}, {Set::Charred, 14, 0, 0}, {Set::Charred, 14, 0, 0}, {Set::Charred, 14, 0, 0},
    {Set::Charred, 16, 0, 0}, {Set::Charred, 16, 0, 0}, {Set::Charred, 16, 0, 0}, {Set::Charred, 16, 0, 0},
};
constexpr int kShockLands = 52;
constexpr Step kShockWay[] = {
    {Set::Shock, 3, 8, 21}, {Set::Shock, 1, 4, 30}, {Set::Shock, 3, 4, 39}, {Set::Shock, 1, 1, 47}, {Set::Shock, 3, 2, 55}, {Set::Shock, 0, 0, 62},
    {Set::Shock, 1, -1, 69}, {Set::Shock, 0, 0, 75}, {Set::Shock, 2, 0, 81}, {Set::Shock, 3, -2, 86}, {Set::Shock, 2, 0, 91}, {Set::Shock, 0, -2, 96},
    {Set::Shock, 0, -1, 100}, {Set::Shock, 5, 0, 105}, {Set::Shock, 5, -1, 108}, {Set::Shock, 5, 0, 111}, {Set::Shock, 5, 0, 113}, {Set::Shock, 5, 0, 116},
    {Set::Shock, 5, 0, 117}, {Set::Shock, 5, 0, 119}, {Set::Shock, 5, 1, 120}, {Set::Shock, 5, 0, 120}, {Set::Shock, 5, 1, 121}, {Set::Shock, 5, 0, 121},
    {Set::Shock, 5, 1, 120}, {Set::Shock, 5, 1, 120}, {Set::Shock, 5, 2, 119}, {Set::Shock, 5, 1, 117}, {Set::Shock, 5, 2, 116}, {Set::Shock, 5, 2, 114},
    {Set::Shock, 5, 2, 111}, {Set::Shock, 5, 2, 109}, {Set::Shock, 5, 2, 106}, {Set::Shock, 5, 2, 103}, {Set::Shock, 5, 2, 103}, {Set::Shock, 5, 3, 99},
    {Set::Shock, 5, 3, 95}, {Set::Shock, 5, 3, 91}, {Set::Shock, 5, 3, 87}, {Set::Shock, 5, 4, 82}, {Set::Shock, 5, 4, 77}, {Set::Shock, 5, 4, 72},
    {Set::Shock, 5, 4, 67}, {Set::Shock, 5, 4, 61}, {Set::Shock, 5, 4, 55}, {Set::Shock, 5, 5, 49}, {Set::Shock, 5, 5, 42}, {Set::Shock, 5, 5, 36},
    {Set::Shock, 5, 5, 29}, {Set::Shock, 5, 5, 22}, {Set::Shock, 5, 5, 14}, {Set::Shock, 5, 5, 7}, {Set::Knife, 4, -7, 0}, {Set::Knife, 4, -6, 0},
    {Set::Knife, 5, -6, 0}, {Set::Knife, 5, -5, 0}, {Set::Knife, 5, -5, 0}, {Set::Knife, 6, -4, 0}, {Set::Knife, 6, -4, 0}, {Set::Knife, 6, -3, 0},
    {Set::Knife, 6, -3, 0}, {Set::Knife, 7, -2, 0}, {Set::Knife, 7, -2, 0}, {Set::Knife, 7, -2, 0}, {Set::Knife, 7, -1, 0}, {Set::Knife, 8, -1, 0},
    {Set::Knife, 8, -1, 0}, {Set::Knife, 8, 0, 0}, {Set::Knife, 8, 0, 0}, {Set::Knife, 9, 0, 0}, {Set::Knife, 9, 0, 0}, {Set::Knife, 9, 0, 0},
    {Set::Knife, 10, 0, 0}, {Set::Knife, 10, 0, 0}, {Set::Knife, 11, 0, 0}, {Set::Knife, 12, 0, 0}, {Set::Knife, 12, 0, 0}, {Set::Knife, 13, 0, 0},
    {Set::Knife, 13, 0, 0}, {Set::Knife, 13, 0, 0}, {Set::Knife, 13, 0, 0}, {Set::Knife, 14, 0, 0}, {Set::Knife, 14, 0, 0}, {Set::Knife, 14, 0, 0},
    {Set::Knife, 14, 0, 0}, {Set::Knife, 14, 0, 0}, {Set::Knife, 15, 0, 0}, {Set::Knife, 15, 0, 0}, {Set::Knife, 15, 0, 0}, {Set::Knife, 15, 0, 0},
    {Set::Knife, 16, 0, 0}, {Set::Knife, 16, 0, 0}, {Set::Knife, 16, 0, 0}, {Set::Knife, 16, 0, 0}, {Set::Knife, 17, 0, 0}, {Set::Knife, 17, 0, 0},
    {Set::Knife, 18, 0, 0}, {Set::Knife, 18, 0, 0}, {Set::Knife, 19, 0, 0}, {Set::Knife, 19, 0, 0}, {Set::Knife, 20, 0, 0}, {Set::Knife, 20, 0, 0},
    {Set::Knife, 20, 0, 0}, {Set::Knife, 20, 0, 0},
};
constexpr int kSmokeStarts = 13;  // Of the electric one, a picture a step.
constexpr int kLiesFor = 32;  // Then the body blinks, a step on and a step off, until the next one drops from the sky.

}  // namespace msa::deaths
