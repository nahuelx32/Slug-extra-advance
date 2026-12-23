#pragma once
// How a soldier dies in the arcade, step by step, measured in the player's clips of 2026-12-23: Tyra's in the one of Fio and Walter's in the one of Marco.
// Which picture, how far ahead of where the soldier stood it goes (back is less than 0) and how high over the floor. Written by logs/clips/ty3/header.py
// from what was found in them. Not in the clips: Tyra's second common death, along the first one's path, and Walter's in
// the air, with the times of the GBA's own animation and the end of his electric one.
#include <cstdint>

namespace msa::deaths {

enum class Set : std::uint8_t { Shot, Tumble, Knife, Burn, Blaze, Charred, Shock };

struct Step {
    Set set;
    std::uint8_t frame;
    std::int8_t ahead;
    std::int16_t up;
};

constexpr int kShotLands = 26;
constexpr Step kShotWay[] = {
    {Set::Shot, 0, 3, 9}, {Set::Shot, 0, 1, 18}, {Set::Shot, 1, 2, 26}, {Set::Shot, 2, 2, 36}, {Set::Shot, 2, 0, 42}, {Set::Shot, 3, -6, 45},
    {Set::Shot, 3, -8, 49}, {Set::Shot, 3, -9, 52}, {Set::Shot, 4, -11, 58}, {Set::Shot, 4, -12, 59}, {Set::Shot, 4, -14, 60}, {Set::Shot, 4, -15, 61},
    {Set::Shot, 5, -19, 63}, {Set::Shot, 5, -19, 63}, {Set::Shot, 5, -21, 62}, {Set::Shot, 5, -23, 58}, {Set::Shot, 5, -23, 58}, {Set::Shot, 6, -23, 51},
    {Set::Shot, 6, -24, 47}, {Set::Shot, 6, -26, 43}, {Set::Shot, 6, -27, 38}, {Set::Shot, 6, -28, 33}, {Set::Shot, 7, -29, 25}, {Set::Shot, 7, -30, 19},
    {Set::Shot, 7, -31, 12}, {Set::Shot, 7, -31, 5}, {Set::Shot, 8, -33, 0}, {Set::Shot, 8, -33, 0}, {Set::Shot, 8, -33, 0}, {Set::Shot, 8, -33, 0},
    {Set::Shot, 8, -33, 0}, {Set::Shot, 8, -33, 0}, {Set::Shot, 9, -38, 0}, {Set::Shot, 9, -38, 0}, {Set::Shot, 9, -38, 0}, {Set::Shot, 10, -41, 0},
    {Set::Shot, 10, -41, 0}, {Set::Shot, 10, -41, 0}, {Set::Shot, 10, -41, 0}, {Set::Shot, 11, -39, 0}, {Set::Shot, 11, -39, 0}, {Set::Shot, 11, -39, 0},
    {Set::Shot, 12, -39, 0}, {Set::Shot, 12, -39, 0}, {Set::Shot, 12, -39, 0}, {Set::Shot, 13, -36, 0}, {Set::Shot, 13, -36, 0}, {Set::Shot, 14, -34, 0},
    {Set::Shot, 14, -34, 0}, {Set::Shot, 14, -34, 0}, {Set::Shot, 15, -31, 0}, {Set::Shot, 15, -31, 0}, {Set::Shot, 16, -26, 0}, {Set::Shot, 16, -26, 0},
    {Set::Shot, 17, -24, 0}, {Set::Shot, 17, -24, 0}, {Set::Shot, 17, -24, 0},
};
constexpr int kTumbleLands = 26;
constexpr Step kTumbleWay[] = {
    {Set::Tumble, 0, 0, 9}, {Set::Tumble, 1, 0, 18}, {Set::Tumble, 2, -1, 26}, {Set::Tumble, 2, -2, 36}, {Set::Tumble, 3, -4, 42}, {Set::Tumble, 3, -6, 45},
    {Set::Tumble, 3, -7, 49}, {Set::Tumble, 3, -9, 52}, {Set::Tumble, 3, -13, 58}, {Set::Tumble, 3, -14, 59}, {Set::Tumble, 3, -16, 60}, {Set::Tumble, 3, -17, 61},
    {Set::Tumble, 3, -20, 63}, {Set::Tumble, 3, -20, 63}, {Set::Tumble, 3, -21, 62}, {Set::Tumble, 3, -24, 58}, {Set::Tumble, 3, -24, 58}, {Set::Tumble, 3, -25, 52},
    {Set::Tumble, 3, -27, 48}, {Set::Tumble, 3, -28, 44}, {Set::Tumble, 3, -28, 39}, {Set::Tumble, 3, -30, 34}, {Set::Tumble, 3, -31, 25}, {Set::Tumble, 3, -32, 19},
    {Set::Tumble, 3, -33, 12}, {Set::Tumble, 3, -34, 5}, {Set::Tumble, 4, -36, 0}, {Set::Tumble, 4, -37, 0}, {Set::Tumble, 5, -38, 0}, {Set::Tumble, 5, -39, 0},
    {Set::Tumble, 6, -40, 0}, {Set::Tumble, 6, -40, 0}, {Set::Tumble, 7, -41, 0}, {Set::Tumble, 7, -41, 0}, {Set::Tumble, 8, -42, 0}, {Set::Tumble, 8, -42, 0},
    {Set::Tumble, 9, -43, 0}, {Set::Tumble, 9, -43, 0}, {Set::Tumble, 10, -43, 0}, {Set::Tumble, 10, -43, 0}, {Set::Tumble, 11, -43, 0}, {Set::Tumble, 11, -43, 0},
    {Set::Tumble, 12, -44, 0}, {Set::Tumble, 12, -44, 0}, {Set::Tumble, 13, -44, 0}, {Set::Tumble, 13, -44, 0}, {Set::Tumble, 14, -44, 0}, {Set::Tumble, 14, -44, 0},
    {Set::Tumble, 15, -44, 0}, {Set::Tumble, 15, -44, 0}, {Set::Tumble, 16, -44, 0}, {Set::Tumble, 16, -44, 0}, {Set::Tumble, 17, -44, 0}, {Set::Tumble, 17, -44, 0},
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
constexpr int kFireLands = 25;
constexpr Step kFireWay[] = {
    {Set::Burn, 0, 0, 2}, {Set::Burn, 0, -2, 11}, {Set::Burn, 1, 0, 18}, {Set::Burn, 2, 0, 25}, {Set::Burn, 3, -1, 33}, {Set::Burn, 4, -2, 44},
    {Set::Burn, 5, -2, 48}, {Set::Burn, 6, -3, 43}, {Set::Burn, 6, -5, 46}, {Set::Burn, 7, -6, 49}, {Set::Blaze, 0, -7, 55}, {Set::Blaze, 0, -8, 56},
    {Set::Blaze, 0, -9, 55}, {Set::Blaze, 1, -11, 54}, {Set::Blaze, 1, -12, 52}, {Set::Blaze, 2, -14, 42}, {Set::Blaze, 2, -15, 39}, {Set::Blaze, 2, -16, 35},
    {Set::Blaze, 2, -18, 31}, {Set::Blaze, 3, -19, 28}, {Set::Blaze, 3, -20, 23}, {Set::Blaze, 3, -21, 17}, {Set::Blaze, 0, -21, 17}, {Set::Blaze, 0, -22, 10},
    {Set::Blaze, 0, -22, 3}, {Set::Blaze, 1, -23, 0}, {Set::Blaze, 1, -23, 0}, {Set::Blaze, 1, -23, 0}, {Set::Blaze, 1, -23, 0}, {Set::Blaze, 2, -24, 0},
    {Set::Blaze, 2, -24, 0}, {Set::Blaze, 2, -24, 0}, {Set::Blaze, 3, -24, 0}, {Set::Blaze, 3, -24, 0}, {Set::Charred, 0, -33, 0}, {Set::Charred, 0, -34, 0},
    {Set::Charred, 0, -34, 0}, {Set::Charred, 1, -34, 0}, {Set::Charred, 1, -34, 0}, {Set::Charred, 1, -34, 0}, {Set::Charred, 2, -34, 0}, {Set::Charred, 2, -34, 0},
    {Set::Charred, 2, -35, 0}, {Set::Charred, 2, -35, 0}, {Set::Charred, 3, -35, 0}, {Set::Charred, 3, -35, 0}, {Set::Charred, 3, -35, 0}, {Set::Charred, 3, -35, 0},
    {Set::Charred, 4, -35, 0}, {Set::Charred, 4, -35, 0}, {Set::Charred, 5, -35, 0}, {Set::Charred, 5, -35, 0}, {Set::Charred, 6, -35, 0}, {Set::Charred, 6, -35, 0},
    {Set::Charred, 7, -35, 0}, {Set::Charred, 7, -35, 0}, {Set::Charred, 7, -35, 0}, {Set::Charred, 8, -35, 0}, {Set::Charred, 8, -35, 0}, {Set::Charred, 9, -35, 0},
    {Set::Charred, 9, -35, 0}, {Set::Charred, 9, -35, 0}, {Set::Charred, 10, -35, 0}, {Set::Charred, 10, -35, 0}, {Set::Charred, 10, -35, 0}, {Set::Charred, 11, -35, 0},
    {Set::Charred, 11, -35, 0}, {Set::Charred, 11, -35, 0}, {Set::Charred, 11, -35, 0}, {Set::Charred, 12, -35, 0}, {Set::Charred, 12, -35, 0}, {Set::Charred, 12, -35, 0},
    {Set::Charred, 13, -35, 0}, {Set::Charred, 13, -35, 0}, {Set::Charred, 13, -35, 0}, {Set::Charred, 14, -35, 0}, {Set::Charred, 14, -35, 0}, {Set::Charred, 14, -35, 0},
    {Set::Charred, 16, -35, 0}, {Set::Charred, 16, -35, 0}, {Set::Charred, 16, -35, 0}, {Set::Charred, 16, -35, 0},
};
constexpr int kShockLands = 52;
constexpr Step kShockWay[] = {
    {Set::Shock, 3, 8, 21}, {Set::Shock, 1, 4, 30}, {Set::Shock, 3, 4, 39}, {Set::Shock, 1, 0, 47}, {Set::Shock, 3, 0, 55}, {Set::Shock, 0, -2, 62},
    {Set::Shock, 1, -5, 69}, {Set::Shock, 0, -5, 75}, {Set::Shock, 2, -6, 81}, {Set::Shock, 3, -9, 86}, {Set::Shock, 2, -9, 91}, {Set::Shock, 0, -12, 96},
    {Set::Shock, 0, -13, 100}, {Set::Shock, 5, -14, 105}, {Set::Shock, 5, -16, 108}, {Set::Shock, 5, -17, 111}, {Set::Shock, 5, -19, 113}, {Set::Shock, 5, -20, 116},
    {Set::Shock, 5, -22, 117}, {Set::Shock, 5, -23, 119}, {Set::Shock, 5, -24, 120}, {Set::Shock, 5, -26, 120}, {Set::Shock, 5, -27, 121}, {Set::Shock, 5, -29, 121},
    {Set::Shock, 5, -30, 120}, {Set::Shock, 5, -31, 120}, {Set::Shock, 5, -32, 119}, {Set::Shock, 5, -34, 117}, {Set::Shock, 5, -35, 116}, {Set::Shock, 5, -36, 114},
    {Set::Shock, 5, -37, 111}, {Set::Shock, 5, -39, 109}, {Set::Shock, 5, -40, 106}, {Set::Shock, 5, -41, 103}, {Set::Shock, 5, -41, 103}, {Set::Shock, 5, -42, 99},
    {Set::Shock, 5, -43, 95}, {Set::Shock, 5, -44, 91}, {Set::Shock, 5, -45, 87}, {Set::Shock, 5, -46, 82}, {Set::Shock, 5, -47, 77}, {Set::Shock, 5, -48, 72},
    {Set::Shock, 5, -49, 67}, {Set::Shock, 5, -50, 61}, {Set::Shock, 5, -51, 55}, {Set::Shock, 5, -52, 49}, {Set::Shock, 5, -53, 42}, {Set::Shock, 5, -54, 36},
    {Set::Shock, 5, -55, 29}, {Set::Shock, 5, -56, 22}, {Set::Shock, 5, -57, 14}, {Set::Shock, 5, -58, 7}, {Set::Knife, 4, -71, 0}, {Set::Knife, 4, -71, 0},
    {Set::Knife, 5, -72, 0}, {Set::Knife, 5, -72, 0}, {Set::Knife, 5, -73, 0}, {Set::Knife, 6, -72, 0}, {Set::Knife, 6, -73, 0}, {Set::Knife, 6, -73, 0},
    {Set::Knife, 6, -73, 0}, {Set::Knife, 7, -73, 0}, {Set::Knife, 7, -73, 0}, {Set::Knife, 7, -74, 0}, {Set::Knife, 7, -73, 0}, {Set::Knife, 8, -73, 0},
    {Set::Knife, 8, -74, 0}, {Set::Knife, 8, -73, 0}, {Set::Knife, 8, -73, 0}, {Set::Knife, 9, -73, 0}, {Set::Knife, 9, -73, 0}, {Set::Knife, 9, -73, 0},
    {Set::Knife, 10, -74, 0}, {Set::Knife, 10, -74, 0}, {Set::Knife, 11, -74, 0}, {Set::Knife, 12, -74, 0}, {Set::Knife, 12, -74, 0}, {Set::Knife, 13, -74, 0},
    {Set::Knife, 13, -74, 0}, {Set::Knife, 13, -74, 0}, {Set::Knife, 13, -74, 0}, {Set::Knife, 14, -74, 0}, {Set::Knife, 14, -74, 0}, {Set::Knife, 14, -74, 0},
    {Set::Knife, 14, -74, 0}, {Set::Knife, 14, -74, 0}, {Set::Knife, 15, -74, 0}, {Set::Knife, 15, -74, 0}, {Set::Knife, 15, -74, 0}, {Set::Knife, 15, -74, 0},
    {Set::Knife, 16, -74, 0}, {Set::Knife, 16, -74, 0}, {Set::Knife, 16, -74, 0}, {Set::Knife, 16, -74, 0}, {Set::Knife, 17, -74, 0}, {Set::Knife, 17, -74, 0},
    {Set::Knife, 18, -74, 0}, {Set::Knife, 18, -74, 0}, {Set::Knife, 19, -74, 0}, {Set::Knife, 19, -74, 0}, {Set::Knife, 20, -74, 0}, {Set::Knife, 20, -74, 0},
    {Set::Knife, 20, -74, 0}, {Set::Knife, 20, -74, 0},
};
constexpr int kWalterShotLands = 24;
constexpr Step kWalterShotWay[] = {
    {Set::Shot, 0, 0, 1}, {Set::Shot, 0, -2, 10}, {Set::Shot, 1, -4, 25}, {Set::Shot, 2, -6, 32}, {Set::Shot, 3, -15, 40}, {Set::Shot, 4, -7, 43},
    {Set::Shot, 4, -9, 47}, {Set::Shot, 5, -7, 51}, {Set::Shot, 6, -7, 55}, {Set::Shot, 6, -8, 56}, {Set::Shot, 7, -7, 57}, {Set::Shot, 7, -8, 58},
    {Set::Shot, 7, -9, 57}, {Set::Shot, 7, -11, 56}, {Set::Shot, 8, -11, 50}, {Set::Shot, 8, -12, 48}, {Set::Shot, 8, -13, 45}, {Set::Shot, 8, -14, 41},
    {Set::Shot, 8, -16, 37}, {Set::Shot, 8, -17, 32}, {Set::Shot, 8, -18, 27}, {Set::Shot, 9, -24, 20}, {Set::Shot, 9, -25, 14}, {Set::Shot, 9, -26, 7},
    {Set::Shot, 9, -26, 0}, {Set::Shot, 10, -32, -3}, {Set::Shot, 10, -32, -3}, {Set::Shot, 10, -32, -3}, {Set::Shot, 10, -32, -3}, {Set::Shot, 10, -32, -3},
    {Set::Shot, 10, -32, -3}, {Set::Shot, 11, -38, -3}, {Set::Shot, 11, -38, -3}, {Set::Shot, 11, -38, -3}, {Set::Shot, 12, -38, -1}, {Set::Shot, 12, -38, -1},
    {Set::Shot, 12, -38, -1}, {Set::Shot, 12, -38, -1}, {Set::Shot, 13, -44, -3}, {Set::Shot, 13, -44, -3}, {Set::Shot, 13, -44, -3}, {Set::Shot, 14, -50, -4},
    {Set::Shot, 15, -50, -4}, {Set::Shot, 15, -50, -4}, {Set::Shot, 16, -50, -4}, {Set::Shot, 17, -52, -4}, {Set::Shot, 17, -52, -4}, {Set::Shot, 18, -52, -5},
    {Set::Shot, 18, -52, -5}, {Set::Shot, 18, -52, -5}, {Set::Shot, 18, -52, -5},
};
constexpr int kWalterTumbleLands = 12;
constexpr Step kWalterTumbleWay[] = {
    {Set::Tumble, 0, 0, 0}, {Set::Tumble, 0, 0, 0}, {Set::Tumble, 0, 0, 0}, {Set::Tumble, 1, 0, 0}, {Set::Tumble, 1, 0, 0}, {Set::Tumble, 1, 0, 0},
    {Set::Tumble, 1, 0, 0}, {Set::Tumble, 2, 0, 0}, {Set::Tumble, 2, 0, 0}, {Set::Tumble, 2, 0, 0}, {Set::Tumble, 2, 0, 0}, {Set::Tumble, 3, 0, 0},
    {Set::Tumble, 4, 0, 0}, {Set::Tumble, 4, 0, 0}, {Set::Tumble, 4, 0, 0}, {Set::Tumble, 6, 0, 0}, {Set::Tumble, 7, 0, 0}, {Set::Tumble, 7, 0, 0},
    {Set::Tumble, 8, 0, 0}, {Set::Tumble, 8, 0, 0}, {Set::Tumble, 8, 0, 0}, {Set::Tumble, 8, 0, 0}, {Set::Tumble, 8, 0, 0}, {Set::Tumble, 8, 0, 0},
};
constexpr int kWalterKnifeLands = 0;
constexpr Step kWalterKnifeWay[] = {
    {Set::Knife, 0, -1, 0}, {Set::Knife, 1, -2, 0}, {Set::Knife, 1, -2, 0}, {Set::Knife, 1, -2, 0}, {Set::Knife, 2, -4, 0}, {Set::Knife, 2, -4, 0},
    {Set::Knife, 2, -4, 0}, {Set::Knife, 2, -4, 0}, {Set::Knife, 3, -5, 0}, {Set::Knife, 3, -5, 0}, {Set::Knife, 4, -5, 0}, {Set::Knife, 5, -5, 0},
    {Set::Knife, 6, -6, 0}, {Set::Knife, 6, -6, 0}, {Set::Knife, 6, -6, 0}, {Set::Knife, 6, -6, 0}, {Set::Knife, 6, -6, 0}, {Set::Knife, 6, -6, 0},
    {Set::Knife, 6, -6, 0}, {Set::Knife, 6, -6, 0}, {Set::Knife, 7, -4, 0}, {Set::Knife, 7, -4, 0}, {Set::Knife, 8, -4, 0}, {Set::Knife, 8, -4, 0},
    {Set::Knife, 9, -4, 0}, {Set::Knife, 10, -3, 0}, {Set::Knife, 11, 0, 0}, {Set::Knife, 11, 0, 0}, {Set::Knife, 12, 2, 0}, {Set::Knife, 12, 2, 0},
    {Set::Knife, 12, 2, 0}, {Set::Knife, 13, 4, 0}, {Set::Knife, 13, 4, 0}, {Set::Knife, 13, 4, 0}, {Set::Knife, 14, 6, 0}, {Set::Knife, 14, 6, 0},
    {Set::Knife, 14, 6, 0}, {Set::Knife, 14, 6, 0},
};
constexpr int kWalterFireLands = 25;
constexpr Step kWalterFireWay[] = {
    {Set::Burn, 0, -5, 2}, {Set::Burn, 0, -7, 11}, {Set::Burn, 1, -8, 18}, {Set::Burn, 2, -8, 26}, {Set::Burn, 3, -11, 34}, {Set::Burn, 4, -12, 43},
    {Set::Burn, 5, -14, 47}, {Set::Burn, 6, -14, 44}, {Set::Burn, 6, -16, 47}, {Set::Burn, 7, -17, 50}, {Set::Burn, 8, -22, 55}, {Set::Burn, 9, -22, 56},
    {Set::Burn, 9, -23, 55}, {Set::Burn, 10, -24, 48}, {Set::Burn, 11, -25, 48}, {Set::Burn, 8, -28, 50}, {Set::Burn, 8, -29, 47}, {Set::Burn, 9, -29, 43},
    {Set::Burn, 9, -31, 39}, {Set::Burn, 10, -31, 28}, {Set::Burn, 11, -32, 25}, {Set::Burn, 11, -33, 19}, {Set::Burn, 8, -36, 17}, {Set::Burn, 9, -36, 10},
    {Set::Burn, 9, -36, 3}, {Set::Burn, 10, -36, -6}, {Set::Burn, 10, -36, -6}, {Set::Burn, 11, -36, -4}, {Set::Burn, 11, -36, -4}, {Set::Burn, 12, -33, -3},
    {Set::Burn, 12, -33, -3}, {Set::Burn, 12, -33, -3}, {Set::Burn, 13, -33, -3}, {Set::Burn, 13, -33, -3}, {Set::Burn, 14, -32, -4}, {Set::Burn, 14, -32, -4},
    {Set::Burn, 14, -32, -4}, {Set::Charred, 0, -33, -4}, {Set::Charred, 0, -33, -4}, {Set::Charred, 0, -33, -4}, {Set::Charred, 1, -39, -4}, {Set::Charred, 1, -39, -4},
    {Set::Charred, 2, -40, -2}, {Set::Charred, 2, -40, -2}, {Set::Charred, 2, -40, -2}, {Set::Charred, 3, -39, -4}, {Set::Charred, 3, -39, -4}, {Set::Charred, 3, -39, -4},
    {Set::Charred, 4, -40, -5}, {Set::Charred, 4, -40, -5}, {Set::Charred, 5, -40, -5}, {Set::Charred, 5, -40, -5}, {Set::Charred, 6, -40, -5}, {Set::Charred, 6, -40, -5},
    {Set::Charred, 7, -40, -6}, {Set::Charred, 7, -40, -6}, {Set::Charred, 7, -40, -6}, {Set::Charred, 8, -41, -6}, {Set::Charred, 8, -41, -6}, {Set::Charred, 9, -41, -7},
    {Set::Charred, 9, -41, -7}, {Set::Charred, 10, -43, -7}, {Set::Charred, 10, -43, -7}, {Set::Charred, 11, -43, -6}, {Set::Charred, 11, -43, -6}, {Set::Charred, 13, -47, -5},
    {Set::Charred, 13, -47, -5}, {Set::Charred, 13, -47, -5}, {Set::Charred, 13, -47, -5}, {Set::Charred, 13, -47, -5},
};
constexpr int kWalterShockLands = 54;
constexpr Step kWalterShockWay[] = {
    {Set::Shock, 3, 14, 6}, {Set::Shock, 3, 11, 13}, {Set::Shock, 4, 9, 22}, {Set::Shock, 3, 7, 31}, {Set::Shock, 4, 5, 40}, {Set::Shock, 3, 3, 48},
    {Set::Shock, 4, 1, 56}, {Set::Shock, 1, -1, 63}, {Set::Shock, 3, -2, 70}, {Set::Shock, 1, -4, 76}, {Set::Shock, 2, -6, 82}, {Set::Shock, 2, -6, 82},
    {Set::Shock, 4, -8, 87}, {Set::Shock, 2, -9, 92}, {Set::Shock, 1, -11, 97}, {Set::Shock, 1, -12, 101}, {Set::Shock, 1, -14, 105}, {Set::Shock, 1, -16, 109},
    {Set::Shock, 1, -17, 112}, {Set::Shock, 1, -20, 114}, {Set::Shock, 1, -20, 117}, {Set::Shock, 1, -22, 118}, {Set::Shock, 1, -23, 120}, {Set::Shock, 1, -24, 121},
    {Set::Shock, 1, -26, 121}, {Set::Shock, 1, -27, 122}, {Set::Shock, 1, -29, 122}, {Set::Shock, 1, -30, 121}, {Set::Shock, 1, -31, 121}, {Set::Shock, 1, -32, 120},
    {Set::Shock, 1, -34, 117}, {Set::Shock, 1, -35, 117}, {Set::Shock, 1, -36, 115}, {Set::Shock, 1, -37, 112}, {Set::Shock, 1, -39, 110}, {Set::Shock, 1, -40, 106},
    {Set::Shock, 1, -41, 103}, {Set::Shock, 1, -42, 99}, {Set::Shock, 1, -43, 95}, {Set::Shock, 1, -44, 91}, {Set::Shock, 1, -45, 87}, {Set::Shock, 1, -46, 82},
    {Set::Shock, 1, -47, 77}, {Set::Shock, 1, -48, 72}, {Set::Shock, 1, -49, 67}, {Set::Shock, 1, -50, 61}, {Set::Shock, 1, -51, 55}, {Set::Shock, 1, -52, 49},
    {Set::Shock, 1, -53, 42}, {Set::Shock, 1, -54, 36}, {Set::Shock, 1, -55, 29}, {Set::Shock, 1, -56, 22}, {Set::Shock, 1, -57, 14}, {Set::Shock, 1, -58, 7},
    {Set::Tumble, 0, -70, -3}, {Set::Tumble, 1, -71, 0}, {Set::Tumble, 1, -71, 0}, {Set::Tumble, 2, -73, 1}, {Set::Tumble, 2, -73, 1}, {Set::Tumble, 2, -73, 1},
    {Set::Tumble, 3, -73, -1}, {Set::Tumble, 3, -73, -1}, {Set::Tumble, 3, -73, -1}, {Set::Tumble, 4, -76, 2}, {Set::Tumble, 4, -76, 2}, {Set::Tumble, 4, -76, 2},
    {Set::Tumble, 6, -75, 0}, {Set::Tumble, 7, -76, 0}, {Set::Tumble, 7, -76, 0}, {Set::Tumble, 8, -76, 0}, {Set::Tumble, 8, -76, 0}, {Set::Tumble, 8, -76, 0},
    {Set::Tumble, 8, -76, 0}, {Set::Tumble, 8, -76, 0}, {Set::Tumble, 8, -76, 0},
};
constexpr int kSmokeStarts = 13, kWalterSmokeStarts = 16;  // Of the electric one, a picture a step.
// The jet of blood of the knife, the third row of sangre.png, a picture for each step, in the clips the same for both.
constexpr std::uint8_t kJetWay[] = {0, 1, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 8, 9};
constexpr int kLiesFor = 32;  // Then the body blinks, a step on and a step off, until the next one drops from the sky.

}  // namespace msa::deaths
