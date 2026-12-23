// Offline level authoring. Play back each route with the shipping solver.
// The resulting layouts are frozen in Resources/levels.txt, not generated on device.
#include "Physics.h"
#include <random>
#include <iostream>
#include <algorithm>
using namespace dew;
std::mt19937 rng(280364);
int pick(int lo, int hi) {
    return std::uniform_int_distribution<int>(lo, hi)(rng);
}
int choose(std::initializer_list<int> options) {
    return *(options.begin() + pick(0, int(options.size()) - 1));
}
bool freeAt(const Level& l, Point q, float radius = 74) {
    for (auto& p : l.pairs)
        if ((q - (p.source - Point{0, 31})).len() < radius ||
            (q - (p.jar + Point{0, 23})).len() < radius)
            return false;
    for (auto& w : l.walls)
        if ((w.p - q).len() < radius + 10)
            return false;
    for (auto& t : l.answer)
        if ((t.p - q).len() < radius)
            return false;
    return true;
}
bool essential(const Level& l) {
    if (!solved(l, l.answer))
        return false;
    for (size_t i = 0; i < l.answer.size(); ++i) {
        auto a = l.answer;
        a.erase(a.begin() + i);
        if (solved(l, a))
            return false;
    }
    return true;
}
bool route(Level& l, int round, int fluid, int count) {
    float sx = pick(11, 69) * 5;
    float sy = pick(8, 16) * 5 + 30;
    if (round == 0) {
        sx = 86;
        sy = 86;
    }
    if (!freeAt(l, {sx, sy - 31}, 84))
        return false;
    Pair p{fluid, {sx, sy}, {-500, -500}};
    Drop d(p);
    l.pairs.push_back(p);
    for (int k = 0; k < count; k++) {
        int frames = k == 0 ? pick(55, count == 1 ? 125 : 91) : pick(26, 79);
        if (round == 0)
            frames = 96;
        for (int j = 0; j < frames || d.delay > 0; ++j)
            if (tick(d, l, l.answer) != -1)
                return false;
        Point at = {std::round(d.p.x), std::round(d.p.y)};
        if (at.x < 53 || at.x > 347 || at.y < 61 || at.y > 426 || !freeAt(l, at, 81))
            return false;
        int kind = k == 0 ? choose({Drum, Slide, Jet}) : pick(0, 3);
        if (round <= 2)
            kind = Drum;
        if (round == 3 || round == 4)
            kind = Slide;
        if (round == 5 || round == 6)
            kind = Jet;
        if (round == 7)
            kind = k == 0 ? Slide : Sponge;
        if (round == 8)
            kind = k == 0 ? Jet : Drum;
        if (round >= 10 && round < 20 && round % 3 == 0 && k == count - 1)
            kind = Sponge;
        int right = at.x < 200 ? 1 : -1;
        if (pick(1, 5) == 1)
            right = -right;
        float angle;
        if (kind == Drum)
            angle = right * pick(3, 12) * 5;
        if (kind == Slide)
            angle = (right == 1 ? 0 : 180) + right * pick(-9, 12) * 5;
        if (kind == Jet)
            angle = (right == 1 ? 0 : 180) + right * pick(-14, 14) * 5;
        if (kind == Sponge)
            angle = pick(-6, 6) * 5;
        if (round == 0)
            angle = 55;
        if (round == 1 && sx < 220)
            return false;
        l.answer.push_back({kind, at, angle});
        d = Drop(p);
        for (int step = 0;; step++) {
            if (step > 640 || tick(d, l, l.answer) != -1)
                return false;
            if (d.hit == int(l.answer.size() - 1))
                break;
        }
    }
    int target = round == 0 ? 430 : pick(round < 6 ? 370 : 255, 450);
    if (d.p.y > target - 45 && d.v.y > 0)
        return false;
    for (int f = 0; f < 500; ++f) {
        if (tick(d, l, l.answer) != -1)
            return false;
        if (d.p.y >= target && d.v.y > 65 && d.delay <= 0) {
            Point q{std::round(d.p.x), float(target)};
            if (q.x < 45 || q.x > 355 || std::abs(q.x - sx) < (round < 10 ? 112 : 57) ||
                !freeAt(l, q + Point{0, 22}, 74))
                return false;
            l.pairs.back().jar = q;
            return essential(l);
        }
    }
    return false;
}
int main() {
    for (int r = 0; r < 50; ++r) {
        int n = r < 24 ? 1 : (r < 42 ? 2 : 3);
        Level l;
        int attempts = 0, fails = 0;
        for (int i = 0; i < n;) {
            int liquid = r < 7 ? 0 : (r < 14 ? 1 : (r < 21 ? 2 : (r + i) % 3));
            int count =
                r < 7
                    ? 1
                    : (r < 16
                           ? 2
                           : (r < 24 ? 3
                                     : (r < 28 ? 1
                                               : (r < 35 ? (i ? 1 : 2)
                                                         : (r < 42 ? 2 : (i < (r - 41) / 3 ? 2 : 1))))));
            Level next = l;
            if (route(next, r, liquid, count)) {
                l = next;
                i++;
                attempts = 0;
            }
            if (++fails > 150000) {
                std::cerr << "stalled " << r << " at " << i << std::endl;
                return 2;
            }
            if (++attempts > 900) {
                i = 0;
                l = Level{};
                attempts = 0;
            }
        }
        int desired = r < 2 ? 0 : std::min(5, 1 + r / 8);
        // Barriers often block the shortest route, without touching the reference route.
        for (int tries = 0; tries < 250 && int(l.walls.size()) < desired; tries++) {
            Point q{float(pick(58, 342)), float(pick(105, 439))};
            if (!freeAt(l, q, 80))
                continue;
            l.walls.push_back({Rock, q, float(choose({0, 0, 15, -15, 30, -30, 90, 90}))});
            if (!essential(l))
                l.walls.pop_back();
        }
        for (auto& item : l.answer)
            l.stock[item.kind]++;
        if (r > 5)
            l.stock[pick(0, 3)]++;
        if (r > 16)
            l.stock[pick(0, 3)]++;
        if (r > 33)
            l.stock[pick(0, 3)]++;
        std::cout << encode(l) << std::endl;
    }
}
