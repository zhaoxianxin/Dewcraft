#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace dew {
// Simulation coordinates are independent of the screen and increase downwards.
constexpr float dt = 1.f / 144, pi = 3.141592654f;
constexpr int goal = 50;
struct Point {
    float x = 0, y = 0;
    Point operator+(Point b) const { return {x + b.x, y + b.y}; }
    Point operator-(Point b) const { return {x - b.x, y - b.y}; }
    Point operator*(float f) const { return {x * f, y * f}; }
    float dot(Point b) const { return x * b.x + y * b.y; }
    float len() const { return std::sqrt(dot(*this)); }
    Point perp() const { return {-y, x}; }
};
inline Point direction(float degrees) {
    float a = degrees * pi / 180;
    return {std::cos(a), std::sin(a)};
}
inline float limit(float x, float l, float r) {
    return std::max(l, std::min(x, r));
}
enum Kind { Drum, Slide, Jet, Sponge, Rock };
struct Part {
    int kind = 0;
    Point p;
    float angle = 0;
    float half() const { return std::array<float, 5>{{37, 46, 30, 34, 49}}[kind]; }
};
struct Pair {
    int type = 0;
    Point source, jar;
    // Ordered effects of successive tools. Empty for classic levels and workshop saves.
    std::string relay = {};
};
struct Level {
    std::vector<Pair> pairs;
    std::vector<Part> walls, answer;
    std::array<int, 4> stock{{0, 0, 0, 0}};
};
struct Drop {
    Point p, v;
    int type = 0;
    float age = 0, delay = 0, cooldown = 0;
    int last = -1, hit = -1;
    Point exit, out;
    int progress = 0;
    std::uint64_t contacts = 0;
    explicit Drop(const Pair& s) : p(s.source), v{0, 35}, type(s.type) {}
};
// Returns -1 while in flight, -2 for a lost droplet, otherwise the jar index.
int tick(Drop& d, const Level& level, const std::vector<Part>& parts);
bool decode(std::string line, Level& level);
std::string encode(const Level& level);
// Trace one source using the same fixed steps as live play. Returns the receiving jar or -2.
int trace(const Level& level, const std::vector<Part>& pieces, const Pair& source,
          int* progress = nullptr);
float rotation(float degrees, bool relay);
bool solved(const Level& l, const std::vector<Part>& pieces);
} // namespace dew
